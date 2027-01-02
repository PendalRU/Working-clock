# Pocket Crew

Pocket Crew runs on a **2.8-inch Cheap Yellow Display (CYD)** with a classic ESP32, 4 MB flash, ST7789V LCD and XPT2046 resistive touch controller. Its 160 × 120 city fills a 320 × 240 landscape screen. Each logical pixel uses a 2 × 2 group of LCD pixels.

Check the LCD controller and pinout before flashing. Some boards sold under the same CYD name use an ILI9341 or different touch hardware. This build initializes the ST7789V directly.

| Component | GPIO on the supported board |
|---|---|
| LCD | SCLK 14, MOSI 13, MISO 12, CS 15, D/C 2, backlight 21 |
| XPT2046 | SCLK 25, MOSI 32, MISO 39, CS 33, IRQ 36 |
| Optional onboard speaker amplifier | 26 |

## Install

Choose **one** file. Both editions use the same display, touch gestures and city artwork.

| Edition | Configuration | Controls and data |
|---|---|---|
| Home Assistant | [pocket.yaml](../pocket.yaml) | ESPHome integration, optional household events, flight routes, indoor sensors and Cast alarm |
| Standalone | [pocket-standalone.yaml](../pocket-standalone.yaml) | Local browser, optional Open-Meteo weather, manual dance and a local alarm |

1. Follow the [manual setup](../INSTALL.md) or [AI installation guide](../INSTALL-AI.md) in a fresh checkout. Keep the entire repository and run commands from its root. Use a separate directory and key for each clock. For multiple Pocket displays give each a unique `esphome.name` in [display.yaml](display.yaml).
2. With the project's Python environment active, run `python tools/configure.py` once for a new device. Enter a 2.4 GHz Wi-Fi network. Standalone also works without a router if you leave the network name blank. Keep the generated `secrets.yaml`, `networks.yaml` and firmware private. Preserve existing keys on upgrades.
3. In your chosen configuration, change `clock_timezone` from `Etc/UTC` to your IANA time zone. For Home Assistant, match its time zone and set `weather_entity` to your weather provider. The default `location_entity` is `zone.home`. The Sun and Moon use its coordinates locally.
4. Back up the existing firmware and settings. Confirm the USB port for this display. Use a USB data cable for the first install or an edition change. For Standalone, change the first line below to `CFG=pocket-standalone.yaml`. Replace `/dev/ttyUSB0` with your port.

```bash
CFG=pocket.yaml
esphome config "$CFG"
esphome compile "$CFG"
esphome upload "$CFG" --device /dev/ttyUSB0
```

5. For **Home Assistant**, add **Pocket Crew** through the ESPHome integration. Use `crew-cyd.local` or the clock's LAN address and `api_encryption_key`. Time comes from Home Assistant or SNTP. For **Standalone**, follow the browser setup below.
6. Keep power connected for at least 65 seconds after reboot. Use **Preview workers** and confirm that **Now showing** returns to **Clock**. For later builds on the same edition and partition layout, compile again and run `esphome upload "$CFG" --device crew-cyd.local`. For direct Wi-Fi, build while online, join the clock's network and replace `crew-cyd.local` with `192.168.4.1`. Standalone updates need the original `ota_encryption_key`. Browser uploads are disabled.

## Standalone browser setup

- On home Wi-Fi, open [crew-cyd.local](http://crew-cyd.local/) or use the display's IP address. If the clock cannot connect for a minute, look for its fallback network.
- Without a router, join **Working Clock Pocket** using `access_point_password`. Stay connected if your phone reports no internet. Open [192.168.4.1](http://192.168.4.1/).
- Sign in as `clock` with `web_password` from `secrets.yaml`. The page is stored on the clock and uses HTTP with digest authentication. Keep it on a trusted local network.
- With internet access, the clock syncs time via SNTP. Offline, set **Manual date and time** in local time, press **Apply manual time**, then check **Clock time**. Repeat after loss of power. This board lacks a battery-backed clock. Before time sync it plays a demonstration.
- For optional outdoor weather, keep **Open-Meteo** off while entering approximate **Weather latitude** and **Weather longitude** in decimal degrees. Use negative values for south or west. The initial pair `0, 0` disables requests. Enable **City weather**, select **Weather effects → Auto** and enable **Open-Meteo**. Check **Weather data** and **Forecast data**. The first request needs a valid clock and internet access. Updates normally run every 15 minutes. Disable **Open-Meteo** to stop requests.
- Use **Dance** for a continuous silent dance. Household notifications, flight feeds and Cast require the Home Assistant edition. Items such as **Doorbell** under **Scene preview** are local animation demos.

When enabled, weather requests send coordinates rounded to two decimal places over HTTPS. Weather data by [Open-Meteo](https://open-meteo.com/) under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/), adapted into pixel animations. Check the [free API terms](https://open-meteo.com/en/terms) before commercial use.

## Double-tap forecast

Press twice in roughly the same spot, releasing fully between taps. Aim for a gap under half a second. **Scene preview → Tap check** lets you practice. Adjust **Touch sensitivity** if the screen misses light presses. **Weather** in the browser or **Weather and air** in Home Assistant opens the same view. Set **Weather duration** from 5 to 60 seconds.

The screen shows current conditions and the next three forecast slots at **08:00, 14:00 and 20:00** local time. The forecast feed requires whole-hour UTC offsets. Without a fresh forecast, the screen shows current conditions only. Standalone gets both from Open-Meteo.

Home Assistant supplies current conditions directly through its weather entity. For forecasts, install the [forecast package](../home-assistant/clock_forecast.yaml) following the [Home Assistant guide](../home-assistant/README.md). Select the Pocket Crew lines in both the reconnect trigger and the list of clock actions. Use an hourly provider reporting °C and verify the actual entity IDs in your installation. **Forecast data** shows the received slots.

In Home Assistant, a six-second air card follows if indoor sensors are available. Map the optional substitutions in `pocket.yaml` to CO₂ in ppm, temperature in °C, relative humidity in percent and an optional CO₂ threshold helper in ppm. Missing readings show dashes. If all indoor readings are missing, the clock skips the extra page. **Air check** can still open it directly.

## Display performance

Both editions target **20 frames per second**. One ESP32 core draws the next frame while the other sends changed regions to the LCD. The scene keeps its full 160 × 120 resolution, pixel shading and weather animation. If the second frame buffer cannot be allocated, the display falls back to sequential updates.

On a 2.8″ ST7789V unit running the Home Assistant firmware, **Frame rate** measured 19.9–20.0 fps in rain with 94% cloud cover across two minute changes. This sensor counts completed transfers over ten seconds. Results vary with the board and scene. For more detail, enable the optional **Display timing** diagnostic entity in Home Assistant. It reports the active mode, rendering and transfer times, skipped frames, SPI errors and memory usage.

## More controls

- **City visitors**, **Street traffic** and **Rare visitors** control automatic street scenes. Use **City preview**, **Event preview** or **Scene preview** to play individual animations. Short weather tests return to the previous setting.
- **Screen backlight** multiplies the day or night brightness. Both **Display** and the backlight must be on. **Rotation** supports 0° and 180°.
- **Alarm enabled** starts off. Double-tap while ringing to snooze for nine minutes or hold for 1.5 seconds to stop. Local alarm audio requires a speaker connected to the board amplifier. Without a speaker, the alarm still appears on screen.

## Flights on the touch LCD

<p align="center">
  <img src="../media/flight-pocket.gif" width="480" alt="A plane travels behind the time on Pocket Crew, with FROM DUBLIN above the clock and PARIS above the aircraft">
</p>

On Pocket Crew, **FROM DUBLIN** fades in where the date normally sits. Long departure names can take over the weekday and scroll beside the temperature. If the origin is unknown, the calendar stays in place. The destination moves above the jet through the gaps in the digits. After the 14-second pass the normal header returns.

Use the **Home Assistant** firmware. Switch on **Air traffic**, **Display**, **Animation** and **Screen backlight**. [Set up the live feed](../home-assistant/README.md#live-flyovers) or [try a sample flight](../home-assistant/README.md#try-a-sample-flight). The [larger LED and desktop boards](../README.md#flights-over-your-city) also show altitude and ground speed.

## Home Assistant extras

- **Google speaker** needs an automation to play audio on the selected receiver. Adapt the [Cast example](../home-assistant/working_clock.yaml) to the Pocket Crew **Alarm state** and **Alarm route** entities. The four route names stay `Speaker 1` through `Speaker 4` even if you customize the labels.
- **Mirror LED alerts** is optional. If you have a second clock, point the two mirror substitutions to its **Now showing** and **Alarm time** entities. This mirrors visuals only. Each alarm and its touch controls stay local.

### Automation actions

Home Assistant exposes these ESPHome actions with the default node name. Check **Developer Tools → Actions** if you changed the name. For household events, use the numeric `notice` action on Pocket Crew. LED-specific button IDs in the example package belong to the matrix firmware.

| Action | Data |
|---|---|
| `esphome.crew_cyd_forecast` | `issued` and `slots` from the forecast package |
| `esphome.crew_cyd_flyover` | `origin`, `city`, `heading` and `paint` from the flight package |
| `esphome.crew_cyd_music_gate` | Send `mode: 1` every five seconds while playing and `mode: 0` on pause or stop. The signal expires after 12 seconds. |
| `esphome.crew_cyd_notice` | `code` 0 clears air alerts, 1 air out, 2 air OK, 3 wash done, 4 welcome home, 5 washing, 6 dryer done, 7 open door, 8 air check, 9 doorbell. Codes 5–7 also require their individual switches. |
| `esphome.crew_cyd_city_status` | `down` is a count of unavailable services and `progress` is a download percentage. Use −1 for unknown or inactive. Refresh every 30 seconds. The feed expires after 100 seconds. |

The optional status feed requires your own source. Without one, **Server activity** reads **Waiting for server** and the clock continues to run.

For offline touch, alarm, animation, scheduling and standalone forecast tests, run `bash pocket/check.sh` with a C++17 compiler. The shared [segment definitions](include/Segments.hpp) come from [SegmentCrew](https://github.com/pcupit/SegmentCrew) under its [MIT license](../upstream/LICENSE).
