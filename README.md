# Working Clock

Every minute, a crew of pixel workers climbs into the clock and rebuilds the time. Watch the change from **20:59 to 21:00**. Two workers meet under the colon to pass a segment from one side to the other.

**[Install it yourself](INSTALL.md)** · **[Quick install for AI assistants](INSTALL-AI.md)** · **[Windows wallpaper](desktop/README.md)** · [Upgrade a clock](INSTALL.md#upgrading-an-older-clock)

<p align="center">
  <img src="media/city-128.gif" width="480" alt="Four digits changing from 20:59 to 21:00 over a sunset city on the 128 × 128 clock">
</p>

Inspired by [Peter Cupit’s SegmentCrew](https://github.com/pcupit/SegmentCrew). Pick one of three ESPHome displays or use your PC. The previews use the project renderers with example times, weather and flight data.

## Pick your display

| Display | Hardware | Home Assistant firmware | Standalone firmware or app |
|---|---|---|---|
| [Pocket Crew](pocket/README.md) | 2.8″ ESP32 CYD, 320 × 240 ST7789V LCD and XPT2046 touch | [pocket.yaml](pocket.yaml) | [pocket-standalone.yaml](pocket-standalone.yaml) |
| [LED 64 × 64](INSTALL.md#hardware) | Waveshare ESP32-S3-RGB-Matrix with one 64 × 64 HUB75E panel | [home-assistant.yaml](home-assistant.yaml) | [standalone.yaml](standalone.yaml) |
| [LED 128 × 128](quad/README.md) | Same controller with four 64 × 64 panels in a 2 × 2 square | [home-assistant-128.yaml](home-assistant-128.yaml) | [standalone-128.yaml](standalone-128.yaml) |
| [Desktop · River District](desktop/README.md) | Windows PC, including 32:9 ultrawide | Runs independently | [Wallpaper Engine](desktop/README.md#wallpaper-engine) · [Frame Rust](desktop/README.md#frame-rust) |

Pocket Crew gives the city a wider skyline and [targets 20 frames per second](pocket/README.md#display-performance) on a dual-core ESP32. The four-panel version adds detail to the buildings and workers. You can set the cable direction and rotate each panel in 90° steps. Both LED builds use **1:32 scan** panels.

On the three physical clocks, **Home Assistant** gives you dashboard controls, household notifications and optional flight tracking. **Standalone** hosts its own control page on the clock. It works without a router and can fetch weather over home Wi-Fi. All six firmware builds support [encrypted Wi-Fi updates](INSTALL.md#wi-fi-updates) after the first USB install.

## River District on your desktop

[![A 32:9 view of workers rebuilding the clock at sunset, with riverside shops, a Ferris wheel and a suspension bridge](media/river-district.png)](desktop/README.md)

**[Download the project ZIP](https://github.com/PendalRU/Working-clock/archive/refs/heads/main.zip)** and extract it. Open `desktop/Clock/index.html` in a browser to try the city. [Install the wallpaper](desktop/README.md) with either Windows engine using the same folder. No ESP32, server or build step is needed.

Move the clock above your icons and the depots follow it. Watch the ferry slip behind the piers, try a thunderstorm or pick **Scene → Flight · example**. There are **48 selectable previews**, including sample notifications. Set **Scene → Automatic** for normal timekeeping. City weather is optional. [Live local aircraft](desktop/air/README.md) require a custom Frame Rust worker.

## A flight overhead and a forecast on tap

| Dublin → Paris | Double-tap for the day ahead |
| --- | --- |
| ![A plane flies behind the digits for 14 seconds with Dublin in the calendar and Paris above the aircraft](media/flight-pocket.gif) | ![Two taps bring up current conditions and three upcoming forecast periods on Pocket Crew](media/forecast-pocket.gif) |
| **Pocket Crew** · The origin takes the place of the date. The destination travels with the plane behind the digits. | **Pocket Crew** · Double-tap the screen. On either LED clock, knock twice on the frame. The clock returns automatically. |

- **Flights.** The optional [Home Assistant flight package](home-assistant/README.md#live-flyovers) checks for aircraft every two minutes within 20 km by default. A plane only appears if its destination is known. Each crossing lasts 14 seconds. Flight coverage depends on the available tracking and route data.
- **Forecast.** See current conditions and the next three local readings at **08:00, 14:00 and 20:00**. At 15:00 that means tonight, tomorrow morning and tomorrow afternoon. Set **Weather duration** from 5 to 60 seconds. Use the [hourly forecast package](home-assistant/README.md#forecast-on-demand) or enable [Open-Meteo in Standalone](INSTALL.md#weather-and-city).

## A city that changes with the weather

| Weather on the 128 × 128 wall | A few visitors on the 64 × 64 panel |
| --- | --- |
| ![The sky changes from sunshine to clouds, rain, lightning and snow](media/weather-128.gif) | ![A bus drives past, a worker drops a wrench and a UFO visits the skyline](media/visitors-64.gif) |
| On Pocket Crew and the 128 × 128 clock, four layers of clouds roll in with the wind. During storms, flashes travel through the clouds and forked lightning occasionally reaches behind the rooftops. | A bus crosses town. A worker drops a wrench and a colleague helps. Keep an eye on the sky for a UFO. |

### How many different scenes can you spot on the physical clocks?

| Display | Random scenes | Total with optional feeds |
| --- | ---: | ---: |
| LED 64 × 64 | **16** | **23** |
| LED 128 × 128 | **27** | **33** |
| Pocket Crew | **27** | **33** |

Between shifts there are **14** random scenes on the 64 × 64 and **25** on the other two clocks. For example, each of three birds has its own artwork and movements. On the 128 × 128 and Pocket Crew, each can land on a digit, rest on a lamp or hop along the street pecking at crumbs. That makes nine different solo bird scenes. During repairs, two more surprises can happen on every model. A worker can drop a new bar on the way in or a removed one on the way out.

The last column includes scheduled visits, seasonal celebrations, music and live events such as passing flights. Some scenes need particular weather. For example, the 64 × 64 clock builds a snowman when it snows, while the other two can randomly pick that scene during snowfall. The counts exclude digit transitions, idle gestures, changes of direction, recolors and full-screen notification cards.

The 128 × 128 and Pocket versions each look for a free moment every 2–5 minutes. A busy clock can skip a turn. Use **City preview** or **Event preview** to see a scene on demand. **Street traffic** and **Rare visitors** control automatic appearances.

## More to try on the physical clocks

- **Workers.** Each worker carries one segment at a time and can hand it to a partner. In **Lively** mode on Pocket Crew and the 128 × 128 clock, each worker independently chooses where to enter and leave. Choose **Classic** for the original routes.
- **Day and night.** Choose the hour and minute colors independently and set a lower brightness for nighttime. The Sun and Moon move across the sky and the buildings shift from warm daylight to cool evening colors.
- **Alarm.** Use a connected speaker or [route the alarm through Home Assistant](home-assistant/README.md#google-speaker-alarm). While it rings, a double-tap or double knock snoozes for nine minutes.
- **At home.** [Connect a doorbell, laundry cycle or air sensor](home-assistant/README.md#connect-events). Workers can dance while a player is active. The rhythm is generated locally without microphone input.

## Try it without hardware

Run `bash tools/check.sh` with a C++17 compiler on Linux. The tests cover all 1,440 daily minute changes, worker routes, forecasts, display mapping and the city schedule. With FFmpeg and DejaVu Sans Bold installed, `bash tools/demo.sh` and `bash tools/gallery.sh` render additional 64 × 64 examples.

## Credits

Thanks to **[Peter Cupit (@pcupit)](https://github.com/pcupit)** for the [original SegmentCrew clock](https://github.com/pcupit/SegmentCrew) on the Cheap Yellow Display. This is an independent adaptation. [Segments.hpp](upstream/Segments.hpp) supplies the seven-segment masks, time formatting and differences from [commit 5e6a9a1](https://github.com/pcupit/SegmentCrew/blob/5e6a9a13a7bd1c60a5f2a841078a2b114f2ec6a5/include/Segments.hpp) under the [original MIT license](upstream/LICENSE).

Built with [ESPHome](https://esphome.io/components/display/hub75/), [Waveshare](https://docs.waveshare.com/ESP32-S3-RGB-Matrix) hardware and a [modified esp-hub75 driver](quad/README.md#display-driver). The [US Naval Observatory](https://aa.usno.navy.mil/data/MoonPhases) provides reference dates for Moon tests. Optional weather data by [Open-Meteo](https://open-meteo.com/) under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/), adapted into pixel animations. [Flight data and privacy](home-assistant/README.md#live-flyovers).
