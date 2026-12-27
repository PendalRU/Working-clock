"""Generate private settings once for either edition. No device connection."""
import base64
import getpass
import json
import os
from pathlib import Path
import secrets
import sys


def create(path, data):
    fd = os.open(path, os.O_CREAT | os.O_EXCL | os.O_WRONLY, 0o600)
    with os.fdopen(fd, "w", encoding="utf-8") as file:
        file.write(data)


def main():
    folder = Path(__file__).resolve().parents[1]
    config, networks = folder / "secrets.yaml", folder / "networks.yaml"
    if any(p.exists() or p.is_symlink() for p in (config, networks)):
        raise SystemExit("Keeping existing settings. Edit your local files to make changes.")
    if not sys.stdin.isatty():
        raise SystemExit("Run in an interactive terminal.")
    ssid = input("2.4 GHz Wi-Fi name (Enter for standalone without a router): ")
    values = {}
    if ssid:
        password = getpass.getpass("Wi-Fi password: ")
        if not password:
            raise SystemExit("Enter a password for the protected Wi-Fi network.")
        values.update(wifi_ssid=ssid, wifi_password=password)
    values.update(
        api_encryption_key=base64.b64encode(secrets.token_bytes(32)).decode("ascii"),
        web_password=secrets.token_urlsafe(15),
        access_point_password=secrets.token_urlsafe(15),
    )
    # Quoted values support punctuation and Unicode in Wi-Fi credentials.
    create(config, "".join(f"{k}: {json.dumps(v, ensure_ascii=False)}\n" for k,v in values.items()))
    create(networks, "- ssid: !secret wifi_ssid\n  password: !secret wifi_password\n" if ssid else "[]\n")
    print("Created secrets.yaml and networks.yaml. Keep both files and all binaries private.")
    if not ssid:
        print("Direct Wi-Fi selected. Use standalone.yaml only.")


if __name__ == "__main__":
    main()
