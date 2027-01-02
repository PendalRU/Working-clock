# Working Clock

Every minute, a crew of pixel workers climbs into the clock and rebuilds the time. Watch the change from **20:59 to 21:00**. Two workers meet under the colon to pass a segment from one side to the other.

**[Install it yourself](INSTALL.md)** · **[Quick install for AI assistants](INSTALL-AI.md)** · **[Windows wallpaper](desktop/README.md)** · [Watch the flights](#flights-over-your-city) · [Upgrade a clock](INSTALL.md#upgrading-an-older-clock)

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

## Flights over your city

Where is that plane going? With [live flights enabled](#how-to-see-real-flights), a nearby aircraft can appear in your pixel sky. Look for the departure city at the top and follow the destination above the wings. The jet flies **behind the digits** for **14 seconds** while the clock keeps running.

All four previews use the same sample route, **Dublin → Paris**. On a live pass, the aircraft's ground track determines which way it flies. The flashing lights and 16 tail and wingtip color schemes are part of the artwork.

### LED panels

| [64 × 64 · Single panel](media/flight-64.gif) | [128 × 128 · Four panels](media/flight-128.gif) |
|:---:|:---:|
| <img src="media/flight-64.gif" width="384" alt="The small LED clock shows FROM DUBLIN beside the temperature as a jet carries the PARIS label behind the time"> | <img src="media/flight-128.gif" width="384" alt="The four-panel clock shows 10668 m, 826 km/h and Dublin above a route marker while a larger jet flies to Paris"> |

**64 × 64** keeps the outdoor temperature on the left. **FROM DUBLIN** fits beside it in five-pixel lettering. A longer city can use the space occupied by **FROM** and scroll if needed. The calendar returns as the jet leaves.

**128 × 128** turns the top of the clock into a [flight board](quad/README.md#flight-board). In this example, **ALT (M)** shows a barometric altitude of **10,668 m**, **KM/H** shows a ground speed of **826 km/h** and **FROM** shows **Dublin**. The little gold jet marks the estimated position **59%** along the route when the plane was detected. It stays there while the larger jet, labeled **PARIS**, crosses the city. Then the temperature and date fade back in.

### Pocket Crew · 320 × 240 touch LCD

<p align="center">
  <img src="media/flight-pocket.gif" width="480" alt="Pocket Crew keeps the temperature and weekday visible while Dublin replaces the date and Paris moves with the plane">
</p>

The wide screen gives the jet a longer stretch of open sky on each side of the clock. **FROM DUBLIN** replaces the date. Longer names use the gap next to the weekday, then the weekday itself if needed. The temperature stays visible.

### Desktop · River District

![A jet bound for Paris flies over River District while a flight board shows the Dublin departure, route progress and estimated times](media/flight-desktop.gif)

Try **Street life → Scene → Flight · example** in a browser, Wallpaper Engine or Frame Rust. The jet leaves twin trails over the city. A separate board fades in at the top right. Move it with **Flight board X / Y** independently of the clock. Choose **Automatic** to end the demo.

![Full desktop flight board for EIN524 from Dublin to Paris, 59 percent along the route, with an estimated 23 minutes left](media/flight-board.png)

| On the full board | How to read the sample |
|---|---|
| **EIN524 · Aer Lingus · A320 · EI-DEI** | Callsign, airline, aircraft type and registration, when available. **DEMO** marks the sample. |
| **DUB → CDG** | Airport codes with **Dublin** and **Paris** below. The small jet marks estimated route progress at the time of the report. It stays at **59%** while the large jet crosses the sky. |
| **318 km left** | Straight-line distance to the destination. The demo shows a **784 km** route. Live mode shows how far the aircraft is from your configured center. |
| **10,668 m · 826 km/h · 127° SE** | Barometric altitude, ground speed and track. An arrow can indicate a climb or descent. |
| **0:34 · 0:23 · 0:57** | Estimated time flown, time left and total duration in hours and minutes. The estimates use the current ground speed and straight-line distances. |

Use **City detail → Ultra** with enough room for the full board. Compact layouts show fewer fields.

### How to see real flights

- **LED and Pocket Crew** — Install the [Home Assistant flight package](home-assistant/README.md#live-flyovers). One check every two minutes can serve all three displays. The default radius is **20 km** around your Home Assistant location, adjustable from 1 to 50 km. Standalone firmware has no flight feed. [Try the Dublin → Paris example](home-assistant/README.md#try-a-sample-flight) on a paired clock without waiting for traffic.
- **Desktop** — The example works offline in both engines. For **LIVE** flights, [build the optional Frame Rust extension](desktop/air/README.md). It checks within **20 km** of the city center you choose, independently of Home Assistant and the weather setting. Wallpaper Engine supports the example only.

Both feeds look for a recent position and a plausible route. They skip unknown destinations and suppress repeat sightings of the same aircraft or callsign for an hour. A quiet sky is normal between matches.

## A forecast on tap

<p align="center">
  <img src="media/forecast-pocket.gif" width="480" alt="Two taps bring up current conditions and three upcoming forecast periods on Pocket Crew">
</p>

Double-tap Pocket Crew or knock twice on either LED clock. See current conditions and the next three local readings at **08:00, 14:00 and 20:00**. At 15:00 that means tonight, tomorrow morning and tomorrow afternoon. Set **Weather duration** from 5 to 60 seconds. The clock returns automatically. Use the [hourly forecast package](home-assistant/README.md#forecast-on-demand) or enable [Open-Meteo in Standalone](INSTALL.md#weather-and-city).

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
