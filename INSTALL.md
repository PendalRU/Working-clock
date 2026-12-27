# Build and install Working Clock

[Home](README.md) · [Home Assistant](#home-assistant) · [Standalone](#standalone) · [Troubleshooting](#troubleshooting)

## Hardware

- **Waveshare ESP32-S3-RGB-Matrix** with 32 MB octal flash and 16 MB octal PSRAM. The tested board has an ESP32-S3-WROOM-2 N32R16V module and a PCF85063 real-time clock.
- One **64×64 HUB75E RGB panel**, 1:32 scan, with address line E. The firmware uses the generic driver and standard two-row scanning.
- A 16-pin HUB75 ribbon cable or the matching direct connector, the panel power cable, a suitable regulated 5 V panel supply sized for the panel's rated current, and a USB data cable.
- Optional RTC backup battery compatible with the Waveshare board for timekeeping while unplugged.

**Disconnect power before wiring.** Follow the [Waveshare wiring instructions](https://docs.waveshare.com/ESP32-S3-RGB-Matrix/Instructions-For-Use) and your panel's power rating. Match 5 V and GND labels and check the connector orientation. Connect the board to the panel's **IN** connector. Use a dedicated supply for the panel. A computer USB port is for programming the controller and cannot supply the panel's full current.

Use the board's **USB** data port for flashing. The separate **POWER** port is for power. See the [ESPHome panel guide](https://esphome.io/components/display/hub75/) and the [board reference](https://docs.waveshare.com/ESP32-S3-RGB-Matrix).

<details>
<summary>Waveshare GPIO map</summary>

| HUB75 / RTC | GPIO |
|---|---|
| R1, G1, B1 | 4, 5, 6 |
| R2, G2, B2 | 7, 15, 16 |
| A, B, C, D, E | 18, 8, 3, 42, 9 |
| LAT, OE, CLK | 40, 2, 41 |
| RTC SDA, SCL | 47, 48 |

The [official pin mapping](https://github.com/waveshareteam/ESP32-S3-RGB-Matrix/blob/main/example/idf_v5.5.2/sdkconfig.defaults) is already in [common/clock.yaml](common/clock.yaml). Other boards and scan layouts require a hardware-specific configuration. The supplied partition table and flash mode are for the 32 MB board above.

</details>

## 1. Prepare the computer

Use a computer with Python 3.12 or 3.13, Git and USB access. The first build needs internet access to download ESPHome and the ESP-IDF toolchain. You can also [download a ZIP](https://github.com/PendalRU/Working-clock/archive/refs/heads/main.zip), extract it and start inside the extracted folder.

```bash
git clone https://github.com/PendalRU/Working-clock.git
cd Working-clock
```

**Linux or macOS**

```bash
python3 -m venv .venv
source .venv/bin/activate
python -m pip install -r requirements.txt
python tools/configure.py
```

**Windows PowerShell**

```powershell
py -3.12 -m venv .venv
$env:Path = "$PWD\.venv\Scripts;$env:Path"
python -m pip install -r requirements.txt
python tools/configure.py
```

Run the commands below in the same terminal. The [ESPHome command-line guide](https://esphome.io/guides/getting_started_command_line/) covers installation on other systems.

## 2. Choose the network and time zone

At the Wi-Fi prompt, enter the name and password of your protected 2.4 GHz network. **For a standalone clock with no router, leave the network name blank and press Enter.** Direct mode still lets you use your phone to manage the clock.

The setup script creates two local files.

| File | Purpose |
|---|---|
| `secrets.yaml` | Wi-Fi details if supplied, a unique Home Assistant API key, a web password and a separate access point password |
| `networks.yaml` | Network references for the standalone edition, or an empty list for direct mode |

Open `secrets.yaml` locally in a text editor when you need a password. Keep both files and compiled binaries private. Git ignores them. The generator preserves existing files. To switch from direct mode to home Wi-Fi, add `wifi_ssid` and `wifi_password` to your local `secrets.yaml` and replace `[]` in `networks.yaml` with the following lines, then flash again.

```yaml
- ssid: !secret wifi_ssid
  password: !secret wifi_password
```

Choose **one** file to flash. In that file change `clock_timezone` from `Etc/UTC` to your IANA time zone, for example `Europe/London` or `America/New_York`. Local time, the weekday and the night schedule all use this setting. The Moon calculation uses UTC. If you have multiple clocks, give each a unique `esphome.name` and use that name instead of `crew64` in the instructions below.

## 3. Flash over USB

Flashing replaces the program on the board. Back up any existing firmware and settings you need first. Connect the controller via its **USB** port. Close any serial monitor. List the available ports with the following command.

```bash
python -m serial.tools.list_ports -v
```

In the examples, replace `/dev/ttyACM0` with your actual device, for example `COM5` on Windows or `/dev/cu.usbmodem…` on macOS. Run only the pair of commands for your chosen edition.

**With Home Assistant**

```bash
esphome config home-assistant.yaml
esphome run home-assistant.yaml --device /dev/ttyACM0 --no-logs
```

**Standalone**

```bash
esphome config standalone.yaml
esphome run standalone.yaml --device /dev/ttyACM0 --no-logs
```

Wait for the upload to finish, then press **RESET** if necessary. The first startup can show **DEMO** until valid time is available. If you only want a build, use `esphome compile` followed by the chosen YAML filename. Updates also use USB. Both editions omit OTA.

## Home Assistant

1. Open **Settings → Devices & services**. Select the discovered **SegmentCrew** device or add the [ESPHome integration](https://www.home-assistant.io/integrations/esphome/) manually.
2. Enter `crew64.local` or the clock's LAN address, port `6053`. Use the value of `api_encryption_key` from your local `secrets.yaml`.
3. Open the device and press **Preview**. A 19-second animation plays and the clock returns to live time.
4. To get the same controls on a dashboard, create a **new empty dashboard** under **Settings → Dashboards**. Open it, select **Edit dashboard → Raw configuration editor** and paste [home-assistant/dashboard.yaml](home-assistant/dashboard.yaml). Replacing the contents of an existing dashboard would overwrite its layout.
5. The template assumes entity IDs such as `light.segmentcrew_hours`. Compare the IDs with those on your device and replace any mismatches before saving. The dashboard uses built-in cards.

The clock can sync from Home Assistant or SNTP. If Home Assistant goes offline, the display keeps running. This edition uses the encrypted native API and has no web control page.

## Standalone

The web interface runs on the ESP32 and its assets are included in the firmware. No Home Assistant server, account or external web service is needed to change settings.

| Connection | How to open the controls |
|---|---|
| Home Wi-Fi | Connect your phone to the same network and open [crew64.local](http://crew64.local/). If local names do not resolve, use the IP address shown in your router. |
| No router | Join **Working Clock** on your phone with `access_point_password`. Stay connected if your phone reports no internet. Open [192.168.4.1](http://192.168.4.1/). |
| Home network unavailable | Allow about one minute for the fallback access point, then follow the no-router instructions. |

Sign in with username **clock** and the separate `web_password` from your local `secrets.yaml`. The control page uses HTTP with Digest authentication. Use a trusted local network and keep port 80 off the internet.

**Setting time offline** — Open **Manual date and time**, enter the current local date and time, then press **Apply manual time**. Check **Clock time** after five seconds. This writes the onboard RTC. If the board later reaches an SNTP server, network time takes over. A compatible backup battery lets the RTC continue while the main power is disconnected.

## Adjust the display

| Control | What it does |
|---|---|
| **Hours** / **Minutes** | Open each RGB light to choose its color. Turn the light on if its digits are hidden. |
| **Brightness** / **Night brightness** | Set the day and night levels from 0.1% to 100%. The default levels are 22% and 4%. |
| **Auto night**, **Night start**, **Night end** | Enable the schedule and set local times. The default is 22:00–08:00. Equal times disable dimming. |
| **Display**, **Animation**, **Seconds** | Switch the display, workers and animated windows, or the seconds bar on and off. |
| **Rotation** | Choose 0°, 90°, 180° or 270°. |
| **Preview** | Run the street handoff once without changing the clock or its calendar. |

Changes appear immediately. Allow about a minute for settings to be saved before disconnecting power.

## Troubleshooting

- **No USB port** — Use a data cable and the USB port. Hold **BOOT** while connecting the cable, release it and try flashing again. Press **RESET** after upload. On Linux check that your user has access to the selected serial port.
- **DEMO keeps playing** — Check that time is available from the network, Home Assistant or the RTC. In standalone mode set the date and time manually.
- **Blank or scrambled panel** — Check the display switch, the panel's separate power feed, IN connector, scan rate and address line E with power disconnected. Other panel types may require driver changes.
- **Time is offset** — Check `clock_timezone` in the edition you flashed. Recompile and upload after changing it.
- **The browser cannot connect** — Confirm that you flashed the standalone edition and that the phone is on the same network. Use the explicit `http://` address. The Wi-Fi password and web password have different purposes.
