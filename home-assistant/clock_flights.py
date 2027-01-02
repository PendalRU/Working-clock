"""One optional, bounded ADS-B lookup for clock_flights.yaml. No HA access token."""
from email.utils import parsedate_to_datetime
import fcntl
import hashlib
import http.client
import json
import math
import os
from pathlib import Path
import re
import sys
import tempfile
import time
import unicodedata

MAX_BYTES = 2 * 1024 * 1024
POLL_SECONDS = 120
STATE = Path(".working-clock-flights.json")


def between(x, lo, hi):
    return type(x) in (float, int) and lo <= x <= hi


def region(lat, lon):
    if not between(lat, -90, 90) or not between(lon, -180, 180) or (lat == lon == 0):
        raise ValueError
    # Snap both axes BEFORE building the URL. The query covers hundreds
    # of kilometres. The radius is applied locally. No proxy or redirects.
    return "/v2/point/%d/%d/130" % (2 * round(lat / 2), 2 * round(lon / 2))


def retry_time(header, now):
    try:
        if header.isdecimal():
            return now + max(POLL_SECONDS, int(header))
        stamp = parsedate_to_datetime(header).timestamp()
        if stamp > now:
            return max(stamp, now + POLL_SECONDS)
    except (ValueError, TypeError, OverflowError, OSError):
        pass
    return now + 900


def request(host, path, timeout, max_bytes):
    conn = http.client.HTTPSConnection(host, timeout=timeout)
    try:
        conn.request("GET", path, headers={"Accept": "application/json",
                                           "User-Agent": "Working-clock/local"})
        reply = conn.getresponse()
        if reply.status in (429, 503):
            return None, retry_time(reply.getheader("Retry-After", "").strip(), time.time())
        if reply.status != 200 or reply.headers.get_content_type() != "application/json":
            raise ValueError
        raw = reply.read(max_bytes + 1)
        if len(raw) > max_bytes:
            raise ValueError
        return json.loads(raw), 0
    finally:
        conn.close()


def fetch(path):
    return request("api.adsb.lol", path, 10, MAX_BYTES)


def distance(lat, lon, y, x):
    a = math.sin(math.radians(y - lat) / 2) ** 2
    b = math.cos(math.radians(lat)) * math.cos(math.radians(y))
    return 12742 * math.asin(min(1, math.sqrt(a + b * math.sin(math.radians(x - lon) / 2) ** 2)))


# Some airports report a suburb or a local name instead of the city served.
CITY_NAMES = {
    "BER": "BERLIN", "FRA": "FRANKFURT", "MUC": "MUNICH", "CGN": "COLOGNE",
    "NUE": "NUREMBERG", "STR": "STUTTGART", "VIE": "VIENNA", "PRG": "PRAGUE",
    "WAW": "WARSAW", "CPH": "COPENHAGEN", "GVA": "GENEVA", "ZRH": "ZURICH",
    "LHR": "LONDON", "LGW": "LONDON", "STN": "LONDON", "LTN": "LONDON",
    "CDG": "PARIS", "ORY": "PARIS", "AMS": "AMSTERDAM", "BRU": "BRUSSELS",
    "FCO": "ROME", "MXP": "MILAN", "VCE": "VENICE", "LIS": "LISBON",
    "ATH": "ATHENS", "JFK": "NEW YORK", "LGA": "NEW YORK", "KEF": "REYKJAVIK",
}


def city_name(airport):
    code = airport.get("iata_code")
    if isinstance(code, str) and code in CITY_NAMES:
        return CITY_NAMES[code]
    name = airport.get("municipality")
    if not isinstance(name, str):
        return ""
    name = re.split(r"[(,/]", name, 1)[0].strip().upper()
    name = name.translate(str.maketrans({"Ł": "L", "Ø": "O", "Æ": "AE", "Đ": "D", "Œ": "OE"}))
    name = "".join(ch for ch in unicodedata.normalize("NFKD", name) if not unicodedata.combining(ch))
    name = " ".join(name.replace(".", " ").replace("'", "").replace("’", "").split())
    if name in {"NO DATA", "UNKNOWN", "NOT AVAILABLE", "NONE", "NULL", "NIL", "NA", "TBD"}:
        return ""
    return name if re.fullmatch(r"[A-Z][A-Z -]{0,22}[A-Z]", name) else ""


def airport_code(airport):
    # Fallback for the FROM column on the detailed panel only.
    for field, pattern in (("iata_code", r"[A-Z]{3}"), ("icao_code", r"[A-Z]{4}")):
        value = airport.get(field)
        if isinstance(value, str):
            code = value.strip().upper()
            if re.fullmatch(pattern, code) and code not in {
                    "NIL", "TBD", "UNK", "NULL", "NONE", "UNKN", "XXXX", "ZZZZ"}:
                return code
    return ""


def verified_route(data, flight, position, heading):
    route = data["response"]["flightroute"]
    if (route.get("callsign_icao") or route.get("callsign")) != flight or route.get("midpoint"):
        return None
    origin, dest = route["origin"], route["destination"]
    def coords(airport):
        lat, lon = airport["latitude"], airport["longitude"]
        if not between(lat, -90, 90) or not between(lon, -180, 180) or lat == lon == 0:
            raise ValueError
        return lat, lon
    start, end = coords(origin), coords(dest)
    if start == end:
        return None
    covered = distance(*position, *start)
    remaining = distance(*position, *end)
    # Callsigns get reused. Reject implausible detours and opposing courses.
    # Near the airport allow for turns in the approach pattern.
    total = covered + remaining
    if not total or total > 1.15 * distance(*start, *end) + 150:
        return None
    lat, lon = map(math.radians, position)
    y, x = map(math.radians, end)
    bearing = math.degrees(math.atan2(math.sin(x-lon)*math.cos(y),
        math.cos(lat)*math.sin(y)-math.sin(lat)*math.cos(y)*math.cos(x-lon)))
    if remaining > 65 and abs((heading-bearing+180) % 360-180) > 70:
        return None
    city = city_name(dest)
    if not city:
        return None
    # Estimate progress from the two great-circle legs at the observed position.
    label = city_name(origin)
    return {"city": city, "origin": label, "board_origin": label or airport_code(origin),
            "progress_pct": round(100 * covered / total)}


def lookup(flight, position, heading):
    # Only a public callsign goes to the route service.
    if not re.fullmatch(r"[A-Z]{3}[0-9][A-Z0-9]{0,4}", flight):
        return None, 0
    try:
        data, pause = request("api.adsbdb.com", "/v0/callsign/" + flight, 4, 65536)
        if pause:
            return None, pause
        return verified_route(data, flight, position, heading), 0
    except (OSError, http.client.HTTPException, ValueError, KeyError, TypeError, AttributeError, RecursionError):
        pass
    return None, 0


def nearest(data, home, now, recent, radius_km):
    stamp = data["now"]
    if not between(stamp, (now - 25) * 1000, (now + 5) * 1000):
        return None
    age = max(0, now - stamp / 1000)
    best = None
    limit = radius_km
    for a in data["ac"]:
        # Restrict to moving, fixed-wing ADS-B aircraft with airline-style
        # callsigns. Ignore flagged, anonymous, emergency and ground traffic.
        if (not isinstance(a, dict) or a.get("type") != "adsb_icao" or a.get("dbFlags", 0) != 0
                or a.get("category") not in ("A1", "A2", "A3", "A4", "A5")
                or a.get("emergency", "none") != "none" or a.get("alert")
                or not between(a.get("alt_baro"), 1, 60000) or not between(a.get("gs"), 60, 700)
                or not between(a.get("seen_pos"), 0, 25 - age)
                or not between(a.get("track"), 0, 360) or a["track"] >= 360
                or not between(a.get("lat"), -90, 90) or not between(a.get("lon"), -180, 180)):
            continue
        plane = str(a.get("hex", "")).lower()
        flight = str(a.get("flight", "")).strip()
        if (not re.fullmatch(r"[a-f0-9]{6}", plane) or
                not re.fullmatch(r"[A-Z]{3}[0-9][A-Z0-9]{0,4}", flight)):
            continue
        km = distance(*home, a["lat"], a["lon"])
        if km > limit:
            continue
        keys = tuple(hashlib.blake2s(k.encode(), digest_size=12).hexdigest() for k in (plane, flight))
        if any(k in recent for k in keys):
            continue
        limit = km
        # ADS-B reports barometric altitude in feet and ground speed in knots.
        best = (round(a["track"]) % 360, keys, flight, (a["lat"], a["lon"]),
                round(a["alt_baro"] * 0.3048), round(a["gs"] * 1.852))
    return best


def poll(home, radius_km, state):
    if not between(radius_km, 1, 50):
        raise ValueError
    path = region(*home)
    now = time.time()
    if now < state.get("retry", 0):
        return {}
    # Leave a little slack for the scheduler running a second late.
    state["retry"] = now + POLL_SECONDS - 5
    recent = state["recent"] = {k: t for k, t in state.get("recent", {}).items() if now - 3600 < t <= now}
    data, retry = fetch(path)
    if retry:
        state["retry"] = retry
        return {}
    excluded = recent.copy()
    for _ in range(3):
        candidate = nearest(data, home, time.time(), excluded, radius_km)
        if not candidate:
            break
        heading, keys, flight, position, altitude, speed = candidate
        route, retry = lookup(flight, position, heading)
        if retry:
            state["retry"] = retry
            break
        if route:
            # Drop a stale fix, even if it was fresh before the route lookup.
            if nearest(data, home, time.time(), excluded, radius_km) != candidate:
                break
            recent.update(dict.fromkeys(keys, time.time()))
            return {**route, "heading": heading, "paint": int(keys[1][-1], 16),
                    "altitude_m": altitude, "speed_kmh": speed}
        excluded.update(dict.fromkeys(keys, now))
    return {}


def run(args):
    lat, lon, radius_km = map(float, args)
    os.umask(0o077)
    with STATE.with_suffix(".lock").open("a") as lock:
        fcntl.flock(lock, fcntl.LOCK_EX | fcntl.LOCK_NB)
        cache = json.loads(STATE.read_text()) if STATE.exists() else {}
        try:
            result = poll((lat, lon), radius_km, cache)
        finally:
            # Persist retry times and one-hour digests before dispatch. No
            # raw aircraft IDs, callsigns or positions are written to disk.
            with tempfile.NamedTemporaryFile(mode="w", dir=STATE.parent, delete=False) as out:
                json.dump(cache, out)
            os.replace(out.name, STATE)
        return result


if __name__ == "__main__":
    try:
        print(json.dumps(run(sys.argv[1:])))
    except Exception:
        # Never pass provider errors, coordinates or raw data into HA logs.
        print("{}")
        sys.exit(1)
