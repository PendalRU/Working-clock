# Working Clock

Pixel workers rebuild a **64×64 LED clock** every minute. Watch the two crews meet under the colon as the time rolls from 20:59 to 21:00.

<p align="center">
  <img src="media/demo.gif" width="448" alt="Time changes from 20:59 to 21:00. Workers climb ladders and carry a bar across the street between the hours and minutes.">
</p>

This ESPHome adaptation is based on [**SegmentCrew by Peter Cupit**](https://github.com/pcupit/SegmentCrew). It runs on the **Waveshare ESP32-S3-RGB-Matrix** with a single HUB75E panel. The GIFs use the same C++ renderer as the clock.

## Choose an edition

| | [Home Assistant](home-assistant.yaml) | [Standalone](standalone.yaml) |
|---|---|---|
| Controls | ESPHome integration and [Clock dashboard](home-assistant/dashboard.yaml) | Password-protected web page on the clock |
| Network | Your 2.4 GHz Wi-Fi | Home Wi-Fi or a direct connection from a phone |
| Time | Home Assistant, SNTP and onboard RTC | SNTP, manual setting and onboard RTC |
| Best for | Automations, scenes and a shared dashboard | A desk or a room with no automation server |

**[Build and flash the clock →](INSTALL.md)** · [Set up Home Assistant](INSTALL.md#home-assistant) · [Control it from a phone](INSTALL.md#standalone)

Both editions have independent RGB colors for hours and minutes, 0.1–100% day and night brightness, an overnight schedule, four rotations and a **Preview** button. Changes are saved on the board. The clock shows a three-letter English weekday, date, Moon phase, seconds bar and a skyline with 29 slowly changing windows.

## How the crew works

<p align="center">
  <img src="media/delivery.gif" width="352" alt="Four workers bring four full-size bars to turn the last digit of 14:27 into an eight.">
</p>

- Each changing digit gets one ladder. The upper worker climbs first, followed by the lower worker.
- Each worker carries **one full-size 11×3 bar** at a time. When 7 becomes 8, four workers bring four bars. Helpers take turns at street level.
- Workers reuse bars on their own digit first. They move closer to pass a bar between levels. The 29 → 30 change stays local.
- When the hours have a spare bar and the minutes need one, both workers descend to street level. The bar changes color as it changes hands. In normal forward time the minutes need an extra bar at 59 → 00. The renderer also supports the reverse handoff in simulation.
- Local changes start at second 52. Street crossings start at 48.5. Every digit is complete on the minute boundary.

## Try it without hardware

On Linux with a C++17 compiler and FFmpeg, run the following from the repository root.

```bash
bash tools/check.sh
bash tools/demo.sh
```

The tests cover all 1,440 daily minute changes, both directions of the street handoff, the one-bar limit, daylight saving transitions, glyphs, Moon phases and low brightness. The demo script regenerates both GIFs in [media/](media/).

## Credits

Thanks to **[Peter Cupit (@pcupit)](https://github.com/pcupit)** for the [original SegmentCrew clock](https://github.com/pcupit/SegmentCrew) and the idea of workers moving seven-segment bars. The original targets the Cheap Yellow Display. This version adapts the scene, hardware and controls for a 64×64 RGB matrix.

[Segments.hpp](upstream/Segments.hpp) supplies the seven-segment masks, time formatting and differences. It is included unchanged from [commit 5e6a9a1](https://github.com/pcupit/SegmentCrew/blob/5e6a9a13a7bd1c60a5f2a841078a2b114f2ec6a5/include/Segments.hpp) with the [original MIT license and copyright notice](upstream/LICENSE). This is an independent adaptation.

Built with [ESPHome](https://esphome.io/components/display/hub75/). Hardware details come from [Waveshare](https://docs.waveshare.com/ESP32-S3-RGB-Matrix). The [US Naval Observatory](https://aa.usno.navy.mil/data/MoonPhases) provides the reference dates for the Moon tests.
