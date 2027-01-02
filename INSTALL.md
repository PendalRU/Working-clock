# Manual installation of Working Clock

[Home](README.md) · [Short AI guide](INSTALL-AI.md) · [Upgrade from USB only](#upgrading-an-older-clock) · [Wi-Fi updates](#wi-fi-updates) · [Home Assistant](#home-assistant) · [Standalone](#standalone) · [Troubleshooting](#troubleshooting)

## Desktop wallpaper

For a **Windows PC**, [download the ZIP](https://github.com/PendalRU/Working-clock/archive/refs/heads/main.zip) and extract it. Open `desktop/Clock/index.html` for a preview. Install the same project in [Wallpaper Engine](desktop/README.md#wallpaper-engine) as a web wallpaper or import the entire `desktop/Clock` folder into [Frame Rust](desktop/README.md#frame-rust). Follow the [desktop guide](desktop/README.md) for settings, updates and optional weather. You can stop here.

## LED 64 × 64, LED 128 × 128 and Pocket Crew touch LCD

Choose **Home Assistant** for dashboard controls and household events, or **Standalone** for a browser interface on the clock. Both support local alarms, weather and encrypted Wi-Fi updates. First installation requires USB.

## Hardware

Pick **one** row and one firmware column. Keep all subdirectories in the same checkout. Each clock should have its own checkout and keys.

| Screen | With Home Assistant | Standalone | Default host | Standalone access point |
|---|---|---|---|---|
| 64 × 64 | [home-assistant.yaml](home-assistant.yaml) | [standalone.yaml](standalone.yaml) | `crew64.local` | Working Clock |
| 128 × 128 | [home-assistant-128.yaml](home-assistant-128.yaml) | [standalone-128.yaml](standalone-128.yaml) | `crew128.local` | Working Clock 128 |
| Pocket Crew | [pocket.yaml](pocket.yaml) | [pocket-standalone.yaml](pocket-standalone.yaml) | `crew-cyd.local` | Working Clock Pocket |

### Pocket Crew

Use the **2.8″ CYD** with a classic ESP32, 4 MB flash, ST7789V LCD and XPT2046 touch controller. Verify the [pinout and touch controls](pocket/README.md) before flashing. Boards sold under similar names can have a different controller. For Pocket Crew, skip ahead to [computer setup](#1-prepare-the-computer).

### LED matrices

- **Waveshare ESP32-S3-RGB-Matrix** with 32 MB octal flash and 16 MB octal PSRAM. The tested board has an ESP32-S3-WROOM-2 N32R16V module and a PCF85063 real-time clock.
- One **64×64 HUB75E RGB panel** for 64 × 64, or [four of them in a square](quad/README.md) for 128 × 128. Use 1:32 scan with address line E. The firmware uses the generic driver and standard two-row scanning.
- A 16-pin HUB75 ribbon cable or the matching direct connector, the panel power cable, a suitable regulated 5 V panel supply sized for the panel's rated current, and a USB data cable.
- Optional compatible plug-in speaker on SPK for the local alarm.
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

The [official pin mapping](https://github.com/waveshareteam/ESP32-S3-RGB-Matrix/blob/main/example/idf_v5.5.2/sdkconfig.defaults) is already in [common/panel64.yaml](common/panel64.yaml) and [quad/display.yaml](quad/display.yaml). Other boards and scan layouts require a hardware-specific configuration. The supplied partition table and flash mode are for the 32 MB board above.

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
| `secrets.yaml` | Wi-Fi details if supplied, separate Home Assistant API and standalone OTA keys, a web password and a separate access point password |
| `networks.yaml` | Network references for the standalone edition, or an empty list for direct mode |

Open `secrets.yaml` locally in a text editor when you need a password. Keep both files and compiled binaries private. Git ignores them. The generator preserves existing files. To switch from direct mode to home Wi-Fi, add `wifi_ssid` and `wifi_password` to your local `secrets.yaml` and replace `[]` in `networks.yaml` with the following lines, then flash again.

```yaml
- ssid: !secret wifi_ssid
  password: !secret wifi_password
```

Choose **one** file to flash. In that file change `clock_timezone` from `Etc/UTC` to your IANA time zone, for example `Europe/London` or `America/New_York`. Local time, the weekday and the night schedule all use this setting. The Moon calculation uses UTC. If you have two clocks of the same model, give each a unique `esphome.name`. Pocket Crew defines it in [pocket/display.yaml](pocket/display.yaml). Use the matching host and action names throughout.

For Home Assistant, match its time zone and set `weather_entity` to a local weather entity before compiling. To see indoor readings after the forecast, set the optional indoor entities to sensors in ppm, °C and %. The Sun and Moon use the coordinates of `zone.home`. Standalone uses the latitude and longitude you enter locally. Keep the four speaker names distinct if you customize them. No weather or speaker setup is required to start using the clock.

## 3. Flash over USB

Flashing replaces the program on the board. Back up any existing firmware and settings you need first. Connect the controller via its **USB** port. Close any serial monitor. List the available ports with the following command.

```bash
python -m serial.tools.list_ports -v
```

In the examples, replace `/dev/ttyACM0` with your actual device, for example `COM5` on Windows or `/dev/cu.usbmodem…` on macOS. The commands below show the two **64 × 64** examples. For another display, replace the filename on **both** lines with the one from [your row](#hardware). Run just one pair. Use the same filename for all future updates to this device.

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

Wait for the upload to finish, then press **RESET** if necessary. The first startup can show **DEMO** until valid time is available. If you only want a build, use `esphome compile` followed by the chosen YAML filename. After the restart, allow at least 65 seconds for startup verification. On four panels, [align the image with Panel test](quad/README.md#align-the-image) after connecting to the controls. Use [Wi-Fi updates](#wi-fi-updates) for future builds of this edition.

## Upgrading an older clock

The first 64 × 64 release used one application slot and had no Wi-Fi uploader. **Install this version over USB once** so the board gets a second slot and a rollback-capable bootloader. If you already have this two-slot version, skip to [Wi-Fi updates](#wi-fi-updates).

1. Back up your previous source folder, local settings, current firmware and any device settings you want to restore. Keep your existing node name, time zone and keys. Move local files into your new checkout if needed. Do not copy the old `crew.csv` or old YAML over the new version.
2. Use the Python environment above and install the pinned requirements. Skip initial configuration when you already have your files.
3. For an older **Standalone** setup, run the following command. It adds a missing key once and leaves existing credentials in place. The **Home Assistant** edition reuses its API key.

```bash
python tools/configure.py --add-ota-key
```

4. Follow [Flash over USB](#3-flash-over-usb). Verify your settings after the reboot. Switching between editions or changing the partition layout also calls for a USB installation.

## Wi-Fi updates

Use the same edition, board name and private settings as the installed clock. Keep a private copy of the previous working build and its source. Wait for any alarm to finish and keep the power stable. The display restarts briefly during an update.

1. Get the new release. For a Git checkout review `git status` and preserve local edits before `git pull --ff-only`. If using a ZIP, extract into a fresh folder, copy your two private YAML files and reapply your substitutions. Check the time zone, weather entity and optional speaker labels.
2. Activate the virtual environment and run `python -m pip install -r requirements.txt`. Choose **one** section below. The examples below use 64 × 64. Substitute the exact filename, host and access point from [your hardware row](#hardware). Check the device address before uploading. You can use its verified LAN IP in place of its local name.

**Home Assistant**

```bash
esphome compile home-assistant.yaml
esphome upload home-assistant.yaml --device crew64.local
```

**Standalone on home Wi-Fi**

```bash
esphome compile standalone.yaml
esphome upload standalone.yaml --device crew64.local
```

**Standalone without a router** — compile while your computer still has internet. Then join **Working Clock** on the computer with `access_point_password` and run the upload command.

```bash
esphome compile standalone.yaml
# Join the clock's Wi-Fi before the next command.
esphome upload standalone.yaml --device 192.168.4.1
```

3. Wait at least 65 seconds after reboot. Open the controls, check the time and your colors, press **Preview** and confirm the clock returns to live time. Uploads are initiated by you. The clock never pulls changes from GitHub by itself.

[ESPHome OTA](https://esphome.io/components/ota/esphome/) authenticates and encrypts the application transfer on TCP 3232. Home Assistant uses `api_encryption_key`. Standalone uses `ota_encryption_key`. Browser firmware uploads are disabled. Keep these keys, backups and binaries private. Do not forward the ports to the internet.

ESPHome requires an experimental ESP-IDF setting for OTA with 32 MB flash on the Waveshare board. The LED builds include it. Keep a USB data cable available for recovery.

The firmware writes to the other app slot. The bootloader can return to the last working slot if a new OTA build resets before confirming startup. This does not detect every functional problem. If the clock is reachable, you can recompile the last good two-slot version and upload it with the original key. A lost key or an unreachable device may require USB recovery. Avoid erasing settings as a first step.

## Home Assistant

1. Open **Settings → Devices & services**. Select **SegmentCrew**, **SegmentCrew 128** or **Pocket Crew** or add the [ESPHome integration](https://www.home-assistant.io/integrations/esphome/) manually.
2. Enter the [host for your screen](#hardware) or the clock's LAN address, port `6053`. Use the value of `api_encryption_key` from your local `secrets.yaml`.
3. Open the device and press **Preview** on LED or **Preview workers** on Pocket. Check that the animation finishes and the clock returns to live time.
4. For the optional LED dashboard, create a **new empty dashboard** under **Settings → Dashboards**. Open it, select **Edit dashboard → Raw configuration editor** and paste [home-assistant/dashboard.yaml](home-assistant/dashboard.yaml). Replacing the contents of an existing dashboard would overwrite its layout.
5. The template assumes entity IDs such as `light.segmentcrew_hours`. Compare the IDs with those on your device and replace any mismatches before saving. The dashboard uses built-in cards. For Pocket Crew start with the ESPHome device controls and use [the Pocket action table](pocket/README.md#automation-actions) when adding custom cards.

See [dashboard and automation setup](home-assistant/README.md) for optional doorbell, laundry, air readings, music and Cast. Start with the dashboard alone.

The clock can sync from Home Assistant or SNTP. If Home Assistant goes offline, the display keeps running. This edition uses the encrypted native API and has no web control page.

## Standalone

The web interface runs on the ESP32 and its assets are included in the firmware. No Home Assistant server, account or external web service is needed to change settings.

| Connection | How to open the controls |
|---|---|
| Home Wi-Fi | Connect your phone to the same network and open [crew64.local](http://crew64.local/), [crew128.local](http://crew128.local/) or [crew-cyd.local](http://crew-cyd.local/). If local names do not resolve, use the IP address shown in your router. |
| No router | Join the [access point for your screen](#hardware) on your phone with `access_point_password`. Stay connected if your phone reports no internet. Open [192.168.4.1](http://192.168.4.1/). |
| Home network unavailable | Allow about one minute for the fallback access point, then follow the no-router instructions. |

Sign in with username **clock** and the separate `web_password` from your local `secrets.yaml`. The control page uses HTTP with Digest authentication. Use a trusted local network and keep port 80 off the internet.

**Setting time offline** — Open **Manual date and time**, enter the current local date and time, then press **Apply manual time**. Check **Clock time** after five seconds. On LED, this writes the onboard RTC. Pocket Crew needs a new manual setting after losing power if it cannot reach a time source. If the board later reaches an SNTP server, network time takes over. A compatible backup battery lets the RTC continue while the main power is disconnected.

## Weather and city

Use **City weather** on LED. On Pocket Crew, enable **City weather** and choose **Weather effects**. Both editions support **Auto**, **Off**, **Clouds only** and **Precipitation only**. Try **Rain (30s)** or **Snow (30s)** to preview an effect without a weather service. The previous mode returns automatically. Enable **Animation** for moving clouds, rain gear and snow scenes.

On Pocket Crew and the 128 × 128 wall, choose **Auto** for the full storm effect. Heavy cloud cover dims the sky while the Sun or Moon still shows through. When the weather provider reports a thunderstorm, flashes move through the clouds and occasional bolts reach the skyline. The rain preview simulates rain alone.

**Double knock the LED frame** or **double-tap the Pocket screen** to see current weather and the next three local times at 08:00, 14:00 and 20:00. Choose **Weather duration** from 5 to 60 seconds. No forecast data yet? The current weather still works on its own. Forecasts require hourly data at whole-hour UTC offsets. Check **Forecast data** after setup.

- On LED, try **City preview → Weather and air**. For unreliable knocks, turn on **Knock calibration** and watch the graph. Use **Knock sensitivity → Custom** and lower **Knock threshold** to detect lighter taps. Exit calibration to use the gesture.
- On Pocket Crew, use **Weather and air** in Home Assistant or **Weather** in Standalone. See the [touch guide](pocket/README.md#double-tap-forecast).

**Home Assistant** reads the current state and wind and cloud attributes of `weather_entity`. Choose a provider that reports these attributes. For the three forecast readings, install the [forecast package](home-assistant/README.md#forecast-on-demand) with an hourly provider reporting °C.

**Nearby flights** are optional. [Compare the four animations](README.md#flights-over-your-city) or [try a local sample](home-assistant/README.md#try-a-sample-flight) on a paired Home Assistant clock. For real aircraft, install the [live flight package](home-assistant/README.md#live-flyovers). To add altitude, speed and route progress to an existing 128 × 128 installation, update the firmware and both flight package files, then use `esphome.crew128_flyover_details`. Existing `flyover_to` automations keep the city labels.

**Standalone** has an optional [Open-Meteo](https://open-meteo.com/en/docs) client. It starts disabled. No API key, account or local server is required for personal use.

1. Connect the clock to home Wi-Fi and make sure it shows the correct time.
2. Open the clock's web page. Leave **Open-Meteo** off while editing. Enter approximate **Weather latitude** and **Weather longitude** in decimal degrees, using a minus sign for south or west. For example, Berlin city center is `52.52`, `13.41`. The initial pair `0, 0` keeps requests disabled.
3. Set **City weather** to **Auto** on LED, or enable **City weather** with **Weather effects → Auto** on Pocket, then turn on **Open-Meteo**. Check **Weather data** after about 15 seconds. The clock sends the selected coordinates rounded to two decimal places to Open-Meteo over HTTPS. Turn off **Open-Meteo** to stop new requests.
4. Current conditions and the forecast refresh every 15 minutes. Cached forecasts expire after 90 minutes. A failed request retries after five minutes. Old conditions disappear after 45 minutes. The clock and local alarm keep running offline.

Weather data by [Open-Meteo](https://open-meteo.com/) under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). The clock maps weather codes and wind into pixel animations. Check the [free API terms](https://open-meteo.com/en/terms) before commercial use.

## Alarm and animations

- On LED with power disconnected, plug a compatible speaker into **SPK** for local audio. Set **Clock volume** low at first. Set **Alarm time** and **Alarm repeat**, then enable **Alarm enabled**. The default is disabled. Options are **Once**, **Every day**, **Weekdays** and **Weekends**. Verify local time and test while awake before relying on the alarm.
- On LED during an alarm, briefly press **BOOT** to snooze for nine minutes. Hold for one to two seconds and release to stop. Use the equivalent **Tools** buttons from the web page or Home Assistant. Avoid holding BOOT during power-up unless you intend to flash over USB.
- Home Assistant owners can configure [Google speaker routing](home-assistant/README.md#google-speaker-alarm). Standalone uses a local speaker. On Pocket Crew, double-tap to snooze and hold for 1.5 seconds to stop. See the [Pocket audio notes](pocket/README.md#more-controls).
- **Worker style** selects **Classic** or **Lively**. In standalone mode turn **Dance** on or off from the browser. It starts off after reboot. Home Assistant can follow playback with the [music automation](home-assistant/README.md#music-dance). The choreography runs at 100 BPM with no microphone input.
- **New Year fireworks** runs from 00:00 through 00:09 on January 1, using local time. Enable both the fireworks switch and **Animation**.

## Adjust the display

The table gives the LED defaults. See the [four-panel controls](quad/README.md#align-the-image) or the [Pocket backlight and rotation settings](pocket/README.md#more-controls) for the other layouts.

| Control | What it does |
|---|---|
| **Hours** / **Minutes** | Open each RGB light to choose its color. Turn the light on if its digits are hidden. |
| **Brightness** / **Night brightness** | Set the day and night levels from 0.1% to 100%. The default levels are 4% and 0.5%. |
| **Auto night**, **Night start**, **Night end** | Enable the schedule and set local times. The default is 22:00–08:00. Equal times disable dimming. |
| **Display**, **Animation**, **Seconds** | Switch the display, workers and animated windows, or the seconds along the curb on and off. |
| **Rotation** | Choose 0°, 90°, 180° or 270°. |
| **Preview** | Run a minute change without resetting the time. |

Changes appear immediately. Allow about a minute for settings to be saved before disconnecting power.

## Troubleshooting

- **Wi-Fi update fails** — Check that you installed the current two-slot edition by USB, are on the correct network and are using the original key. Test with the IP instead of mDNS. The browser password cannot authorize an upload.
- **No weather** — Check **City weather**, the source, the clock time and **Weather data**. In direct mode the previews still work. Live standalone conditions require internet.
- **No USB port** — Use a data cable and the USB port. Hold **BOOT** while connecting the cable, release it and try flashing again. Press **RESET** after upload. On Linux check that your user has access to the selected serial port.
- **DEMO keeps playing** — Check that time is available from the network, Home Assistant or the RTC. In standalone mode set the date and time manually.
- **Blank or scrambled panel** — Check the display switch, the panel's separate power feed, IN connector, scan rate and address line E with power disconnected. Other panel types may require driver changes.
- **Time is offset** — Check `clock_timezone` in the edition you flashed. Recompile and upload after changing it.
- **The browser cannot connect** — Confirm that you flashed the standalone edition and that the phone is on the same network. Use the explicit `http://` address. The Wi-Fi password and web password have different purposes.
