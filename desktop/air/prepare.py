"""Prepare an opt-in Frame Rust wallpaper and matching source patch offline."""

import argparse
import json
import shutil
from decimal import Decimal, InvalidOperation, ROUND_HALF_UP
from pathlib import Path

AIR = Path(__file__).resolve().parent
SOURCE = AIR.parent / "Clock"
OUTPUT = AIR.parents[1] / "build" / "desktop"


def coordinate(text, limit):
    try:
        value = Decimal(text)
    except InvalidOperation:
        raise ValueError("Use decimal degrees with a decimal point.") from None
    if not value.is_finite() or not -limit <= value <= limit:
        raise ValueError(f"Coordinate must be finite and between {-limit} and {limit}.")
    return value


def prepare(lat, lon):
    def rounded(value, places):
        return value.quantize(Decimal(places), rounding=ROUND_HALF_UP)

    script = (SOURCE / "flight.js").read_text(encoding="utf-8")
    if script.count("CENTRE=null") != 1:
        raise ValueError("Expected the unconfigured desktop/Clock/flight.js.")
    centre = f'[{rounded(lat, "0.01")},{rounded(lon, "0.01")}]'
    script = script.replace("CENTRE=null", "CENTRE=" + centre)

    template = (AIR / "Working-Clock.patch.in").read_text(encoding="utf-8")
    for token, value in (("@LAT@", lat), ("@LON@", lon)):
        if template.count(token) != 1:
            raise ValueError("Unexpected patch template.")
        template = template.replace(token, str(rounded(value, "0.1")))

    project = json.loads((SOURCE / "project.json").read_text(encoding="utf-8"))
    props = project["general"]["properties"]
    if (project["title"] != "Working Clock · River District"
            or project["file"] != "index.html" or "localflights" in props):
        raise ValueError("Expected the stock River District project.")
    if any(field["order"] == 21 for field in props.values()):
        raise ValueError("The Live flights position in project.json is already taken.")
    props["localflights"] = {
        "type": "bool", "text": "Live flights", "value": False, "order": 21
    }
    project["general"]["properties"] = dict(sorted(props.items(), key=lambda item: item[1]["order"]))

    try:
        OUTPUT.mkdir(parents=True, exist_ok=False)
    except FileExistsError:
        raise ValueError("build/desktop already exists. Move it aside before running again.") from None
    clock = OUTPUT / "Clock"
    shutil.copytree(SOURCE, clock)
    (clock / "flight.js").write_text(script, encoding="utf-8", newline="\n")
    (clock / "project.json").write_text(
        json.dumps(project, indent=2, ensure_ascii=False) + "\n", encoding="utf-8", newline="\n"
    )
    (OUTPUT / "Working-Clock.patch").write_text(template, encoding="utf-8", newline="\n")
    print("Prepared build/desktop/Clock and build/desktop/Working-Clock.patch.")
    print("Live flights are off. Follow desktop/air/README.md to build the Windows worker.")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("latitude", help="Public city centre, decimal degrees north")
    parser.add_argument("longitude", help="Public city centre, decimal degrees east")
    args = parser.parse_args()
    try:
        prepare(coordinate(args.latitude, 90), coordinate(args.longitude, 180))
    except (ValueError, KeyError, OSError) as exc:
        parser.error(str(exc))


if __name__ == "__main__":
    main()
