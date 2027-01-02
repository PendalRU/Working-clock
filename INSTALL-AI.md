# Working Clock · AI quick install

Use a local checkout of [PendalRU/Working-clock](https://github.com/PendalRU/Working-clock). Confirm the target first.

**Windows desktop** — Skip ESPHome, USB and device configuration. Preserve the entire `desktop/Clock` directory in a stable location, backing up any existing installation. Use [Wallpaper Engine](desktop/README.md#wallpaper-engine) to import `index.html` as a web wallpaper, or [Frame Rust](desktop/README.md#frame-rust) to import its containing folder with `project.json`. Check local time, settings and **Scene → Flight · example**, then restore **Automatic**. Verify the applied desktop separately from the browser preview. Leave network features off unless requested. [Optional live flights](desktop/air/README.md) need a separate source build for Frame Rust. Stop here.

**Physical clock** — Keep the directory structure and default ESPHome build path. Use one checkout per device. Keep credentials, raw configuration output, generated C++ and firmware private.

| Device | Home Assistant CFG | Standalone CFG | HOST | Direct Wi-Fi |
|---|---|---|---|---|
| 64 × 64 | `home-assistant.yaml` | `standalone.yaml` | `crew64.local` | Working Clock |
| 128 × 128 | `home-assistant-128.yaml` | `standalone-128.yaml` | `crew128.local` | Working Clock 128 |
| Pocket | `pocket.yaml` | `pocket-standalone.yaml` | `crew-cyd.local` | Working Clock Pocket |

1. Confirm the device, edition, IANA time zone and install type. Verify [LED hardware](INSTALL.md#hardware) (Waveshare ESP32-S3-RGB-Matrix 32 MB octal flash, 16 MB PSRAM, one or four 64 × 64 HUB75E 1:32 panels) or [Pocket pinout](pocket/README.md) (2.8″ CYD, ESP32 4 MB, ST7789V, XPT2046). Disconnect power before wiring. LED panels need their rated 5 V supply. Connect data to IN and chain OUT → IN around the perimeter for four panels.
2. Set `CFG` and `HOST` from the row. Preserve the existing firmware, device settings, name and keys when upgrading. In a Python 3.12/3.13 venv from the repo root, run `python -m pip install -r requirements.txt`.
3. New device only — user runs `python tools/configure.py` privately. Blank SSID selects Standalone direct mode. Reuse existing `secrets.yaml` and `networks.yaml` on upgrade. For a legacy standalone setup missing its OTA key use `python tools/configure.py --add-ota-key` once.
4. Set `clock_timezone` in the chosen root file. For HA match its time zone and `weather_entity`. Run `esphome config "$CFG"` then `esphome compile "$CFG"`. Stop on failure. For a build-only request, stop after compilation.
5. For an authorized first install, single-slot firmware, partition change or edition change, identify the USB port with `python -m serial.tools.list_ports -v`. Confirm the target and use `esphome upload "$CFG" --device "$PORT"`. For a compatible existing OTA clock use `esphome upload "$CFG" --device "$HOST"` with the original keys. Verify the LAN IP if mDNS fails. Direct mode — compile online, join the named access point, use `192.168.4.1`. Never enable plaintext fallback.
6. Keep stable power for at least 65 seconds after reboot. HA uses ESPHome port 6053 and `api_encryption_key`. Standalone uses `http://HOST/`, user `clock` and `web_password`. Offline use **Manual date and time → Apply manual time**. For 128 × 128 set [Panel test, chain and rotations](quad/README.md#align-the-image). Verify time and **Preview** or **Preview workers** returning to live time. Keep alarms silent during checks.
7. Only if requested, configure [HA hourly forecasts](home-assistant/README.md#forecast-on-demand), [live flights](home-assistant/README.md#live-flyovers) or [Standalone Open-Meteo](INSTALL.md#weather-and-city). Match actual device IDs. For flights use the matching Python and YAML files. Use `flyover_details` for the 128 × 128 board if available, `flyover_to` for older LED firmware or 64 × 64, and `flyover` for Pocket. Double knock the LED frame or double-tap Pocket for weather. Report build, transfer and live verification separately. See [troubleshooting](INSTALL.md#troubleshooting) before USB recovery.
