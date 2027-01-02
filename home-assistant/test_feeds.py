"""Offline package/template checks and ADS-B fixtures. Never contact HA or flight providers."""
import ast
from datetime import datetime, timedelta, timezone
from pathlib import Path
import sys
import unittest
from unittest.mock import patch
from zoneinfo import ZoneInfo

import jinja2
import yaml

ROOT = Path(__file__).resolve().parent
sys.path.insert(0, str(ROOT))
import clock_flights as f


def package(name):
    # Exercise all three example entries at once.
    data = (ROOT / f"clock_{name}.yaml").read_text()
    default = yaml.safe_load(data)
    assert len(default["automation"][0]["actions"][0]["variables"]["clocks"]) == 1
    return yaml.safe_load(data.replace("# - ", "- "))["automation"][0]["actions"]


class Templates(unittest.TestCase):
    def test_forecast(self):
        actions = package("forecast")
        cfg = actions[0]["variables"]
        self.assertEqual(len(cfg["clocks"]), 3)
        tz = ZoneInfo("America/New_York")
        env = jinja2.Environment(undefined=jinja2.StrictUndefined)
        template = env.from_string(actions[4]["variables"]["slots"])
        for month, day in [(3, 8), (11, 1)]:
            # Both DST transitions. 60 disordered rows plus repeats and broken data.
            base = datetime(2026, month, day, 0, tzinfo=timezone.utc)
            expected = []
            rows = []
            for offset in range(60):
                dt = base + timedelta(hours=offset)
                if 0 < offset <= 48 and dt.astimezone(tz).hour in (8, 14, 20):
                    expected.append(f"{int(dt.timestamp() // 60)},rainy,-32")
                rows.append(dict(datetime=dt.isoformat(), condition="rainy", temperature=-3.2))
            rows += [rows[0], {}, dict(rows[12], temperature=True), dict(rows[12], condition="bad")]
            wire = template.render(source=cfg["source"], issued=int(base.timestamp() // 60),
                                   report={cfg["source"]: {"forecast": rows[::-1] + rows}},
                                   as_datetime=lambda s, default: datetime.fromisoformat(s),
                                   as_timestamp=datetime.timestamp, as_local=lambda dt: dt.astimezone(tz))
            self.assertEqual(wire, "v1|" + ";".join(expected[:6]))
            self.assertLessEqual(len(wire), 200)

    def test_flight_gates(self):
        actions = package("flights")
        clocks = actions[0]["variables"]["clocks"]
        self.assertEqual(len(clocks), 3)
        ready = actions[1]["variables"]["ready"]
        self.assertEqual(ready, actions[5]["variables"]["still_ready"])
        env = jinja2.Environment(undefined=jinja2.StrictUndefined)
        check = env.from_string(ready)
        values = {}
        for clock in clocks:
            p = clock["prefix"]
            values.update({
                f"time.{p}_night_start": "22:00:00", f"time.{p}_night_end": "08:00:00",
                f"switch.{p}_auto_night": "on", f"switch.{p}_display": "on",
                f"switch.{p}_animation": "on", f"sensor.{p}_now_showing": "Clock",
                f"sensor.{p}_alarm_state": "Off", f"select.{p}_air_traffic": "Live",
                f"switch.{p}_air_traffic": "on", f"light.{p}_screen_backlight": "on",
            })

        def targets(hour):
            return ast.literal_eval(check.render(
                clocks=clocks, now=lambda: datetime(2026, 5, 1, hour),
                states=values.get, is_state=lambda k, v: values.get(k) == v,
                has_value=lambda k: values.get(k) not in (None, "unknown", "unavailable")))

        self.assertEqual(targets(8), [clock["send"] for clock in clocks])
        self.assertEqual(targets(22), [])
        self.assertEqual(targets(7), [])
        values["sensor.segmentcrew_alarm_state"] = "Ringing"
        values["select.segmentcrew_128_air_traffic"] = "Off"
        self.assertEqual(targets(15), ["esphome.crew_cyd_flyover"])
        values["light.pocket_crew_screen_backlight"] = "off"
        self.assertEqual(targets(15), [])


NOW = 1800000000
HOME = (52.1, 13.1)


def plane(**changes):
    return dict(dict(hex="abc012", type="adsb_icao", category="A3", flight="TST123  ",
                     alt_baro=32000, gs=380, seen_pos=1.2, track=124.7, lat=52.12, lon=13.1), **changes)


def route(**changes):
    sample = dict(callsign_icao="TST123", origin=dict(latitude=53.6, longitude=10, municipality="Hamburg"),
                  destination=dict(municipality="Wrocław", iata_code="WRO", latitude=51.1, longitude=16.9))
    return {"response": {"flightroute": {**sample, **changes}}}


class Flights(unittest.TestCase):
    def setUp(self):
        self.enterContext(patch.object(f.http.client, "HTTPSConnection", side_effect=AssertionError("Offline test")))
        self.clock = self.enterContext(patch.object(f.time, "time", return_value=NOW))
        self.traffic = {"now": NOW * 1000, "ac": [plane()]}
        self.fetch = self.enterContext(patch.object(f, "fetch", return_value=(self.traffic, 0)))
        self.lookup = self.enterContext(patch.object(f, "request", return_value=(route(), 0)))

    def test_sanitized_pass_and_duplicate(self):
        cache = {}
        result = f.poll(HOME, 20, cache)
        self.assertEqual(result, {"heading": 125, "city": "WROCLAW", "origin": "HAMBURG", "paint": 12,
                                  "board_origin": "HAMBURG", "progress_pct": 48,
                                  "altitude_m": 9754, "speed_kmh": 704})
        self.fetch.assert_called_once_with("/v2/point/52/14/130")
        self.lookup.assert_called_once_with("api.adsbdb.com", "/v0/callsign/TST123", 4, 65536)
        for word in ("TST123", "abc012", "52.1"):
            self.assertNotIn(word, str(cache))
        self.clock.return_value += 120
        self.traffic["now"] += 120000
        self.assertFalse(f.poll(HOME, 20, cache))
        self.lookup.assert_called_once()

    def test_action_payloads(self):
        steps = package("flights")
        send = steps[-1]["repeat"]["sequence"][0]
        env = jinja2.Environment(undefined=jinja2.StrictUndefined)
        template = env.from_string(send["data"])
        self.lookup.return_value = (route(origin=dict(latitude=53.6, longitude=10,
                                                       iata_code="HAM", municipality="Unknown")), 0)
        flight = f.poll(HOME, 20, {})
        basic = dict(heading=125, city="WROCLAW", origin="", paint=12)
        board = dict(basic, origin="HAM", altitude_m=9754, speed_kmh=704, progress_pct=48)
        targets = [row["send"] for row in steps[0]["variables"]["clocks"]]
        self.assertEqual(targets, ["esphome.crew64_flyover_to", "esphome.crew128_flyover_details",
                                   "esphome.crew_cyd_flyover"])
        for action in targets + ["esphome.crew128_flyover_to"]:
            payload = ast.literal_eval(template.render(flight=flight, repeat={"item": action}))
            self.assertEqual(payload, board if action == targets[1] else basic)
        self.fetch.assert_called_once()
        self.lookup.assert_called_once()

    def test_units_and_route_marker(self):
        for feet, knots, m, kmh in [(1, 60, 0, 111), (35000, 446, 10668, 826), (60000, 700, 18288, 1296)]:
            self.traffic["ac"] = [plane(alt_baro=feet, gs=knots)]
            data = f.poll(HOME, 20, {})
            self.assertEqual((data["altitude_m"], data["speed_kmh"]), (m, kmh))
        # A flight crossing the date line still has a short eastbound route.
        sample = route(origin=dict(latitude=0, longitude=170, icao_code="TEST"),
                       destination=dict(latitude=0, longitude=-170, municipality="Example"))
        for lon, pct in [(170, 0), (175, 25), (180, 50), (-175, 75), (-170, 100)]:
            details = f.verified_route(sample, "TST123", (0, lon), 90)
            self.assertEqual(details["progress_pct"], pct)
            self.assertEqual(details["board_origin"], "TEST")
        self.assertEqual(f.airport_code({"iata_code": [], "icao_code": "ZZZZ"}), "")

    def test_reject(self):
        for changes in (dict(alt_baro="ground"), dict(seen_pos=30), dict(flight="?"), dict(dbFlags=1),
                        dict(emergency="lifeguard"), dict(lat=52.3), dict(track=360), dict(type="mlat")):
            self.traffic["ac"] = [plane(**changes)]
            self.assertFalse(f.poll(HOME, 20, {}))
        self.lookup.assert_not_called()
        self.assertFalse(f.verified_route(route(), "TST123", HOME, 310))
        self.assertFalse(f.verified_route(route(), "TST123", (18, 60), 125))
        self.assertFalse(f.verified_route(route(callsign_icao="TST234"), "TST123", HOME, 125))
        self.assertFalse(f.verified_route(route(midpoint={"name": "Stop"}), "TST123", HOME, 125))
        for value in (None, "unknown", "N/A", "TBD", "NO DATA", "", "NULL", "NOT AVAILABLE"):
            self.assertFalse(f.city_name(dict(municipality=value)))

    def test_retries_and_no_fallback(self):
        self.traffic["ac"] = [plane(hex=f"abc00{i}", flight=f"TST{i}") for i in range(4)]
        self.lookup.return_value = ({"response": "unknown"}, 0)
        self.assertFalse(f.poll(HOME, 20, {}))
        self.assertEqual(self.lookup.call_count, 3)
        self.lookup.return_value = (None, NOW + 900)
        cache = {}
        self.assertFalse(f.poll(HOME, 20, cache))
        self.clock.return_value += 600
        self.assertFalse(f.poll(HOME, 20, cache))
        self.assertEqual(self.fetch.call_count, 2)

    def test_expired_after_lookup(self):
        def slow(*args):
            self.clock.return_value += 25
            return route(), 0
        self.lookup.side_effect = slow
        self.assertFalse(f.poll(HOME, 20, {}))


if __name__ == "__main__":
    unittest.main()
