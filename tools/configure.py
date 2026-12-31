"""Generate private settings once for either edition. No device connection."""
import argparse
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


def new_key():
    return base64.b64encode(secrets.token_bytes(32)).decode("ascii")


def add_ota_key(config):
    """Upgrade a generated standalone setup, keeping credentials and comments."""
    import yaml
    if config.is_symlink() or not config.is_file():
        raise SystemExit("Expected a regular secrets.yaml from the previous release.")
    with config.open("r+b") as f:
        data = f.read()
        try:
            values = yaml.safe_load(data)
        except yaml.YAMLError:
            raise SystemExit("Cannot read secrets.yaml. Check it locally.") from None
        if not isinstance(values, dict) or not {"web_password", "access_point_password"} <= values.keys():
            raise SystemExit("Expected an existing standalone configuration.")
        if "ota_encryption_key" in values:
            print("Keeping the existing standalone OTA key.")
            return
        addition = ('\n' if not data.endswith(b'\n') else '') + 'ota_encryption_key: ' + json.dumps(new_key()) + '\n'
        try:
            merged = yaml.safe_load(data + addition.encode())
        except yaml.YAMLError:
            raise SystemExit("Cannot append safely to this YAML. Existing settings unchanged.") from None
        if not isinstance(merged, dict) or merged.pop("ota_encryption_key", None) is None or merged != values:
            raise SystemExit("Existing settings unchanged. Check the YAML format locally.")
        f.seek(0, os.SEEK_END)
        f.write(addition.encode())
    print("Added a standalone OTA key. Back up secrets.yaml privately.")


def main():
    folder = Path(__file__).resolve().parents[1]
    config, networks = folder / "secrets.yaml", folder / "networks.yaml"
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--add-ota-key", action="store_true", help="Add only the missing standalone OTA key to existing settings")
    if parser.parse_args().add_ota_key:
        add_ota_key(config)
        return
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
        api_encryption_key=new_key(),
        ota_encryption_key=new_key(),
        web_password=secrets.token_urlsafe(15),
        access_point_password=secrets.token_urlsafe(15),
    )
    # Quoted values support punctuation and Unicode in Wi-Fi credentials.
    create(config, "".join(f"{k}: {json.dumps(v, ensure_ascii=False)}\n" for k,v in values.items()))
    create(networks, "- ssid: !secret wifi_ssid\n  password: !secret wifi_password\n" if ssid else "[]\n")
    print("Created secrets.yaml and networks.yaml. Keep both files and all binaries private.")
    if not ssid:
        print("Direct Wi-Fi selected. Use a standalone profile.")


if __name__ == "__main__":
    main()
