# Working Clock

Pixel workers climb ladders and trade glowing bars to rebuild a 64×64 LED clock every minute. Choose **Home Assistant** or **Standalone**. Both editions support encrypted Wi-Fi updates after the first USB installation.

## How do you want to install it?

| [Install it yourself](INSTALL.md) | [Install with an AI assistant](INSTALL-AI.md) |
| --- | --- |
| Step-by-step wiring, setup, controls and troubleshooting. | A short, self-contained guide for an agent with terminal access. Give it this link and your choice of edition. |

Already have the original USB-only firmware? [Upgrade once over USB](INSTALL.md#upgrading-an-older-clock) to enable Wi-Fi updates.

<p align="center">
  <img src="media/demo.gif" width="416" alt="At 20:59 two crews meet below the colon, pass a full-size bar and rebuild the digits for 21:00.">
</p>

Based on [**SegmentCrew by Peter Cupit**](https://github.com/pcupit/SegmentCrew). This version runs on a **Waveshare ESP32-S3-RGB-Matrix** and a **64×64 HUB75E** panel. The GIFs use the clock's C++ renderer.

## Choose an edition

| | [Home Assistant](home-assistant.yaml) | [Standalone](standalone.yaml) |
|---|---|---|
| Controls | ESPHome entities and an optional [dashboard](home-assistant/dashboard.yaml) | Password-protected web controls hosted on the clock |
| Network | 2.4 GHz home Wi-Fi | Home Wi-Fi or the clock's own access point |
| Time | Home Assistant, SNTP and onboard RTC | SNTP, manual setting and onboard RTC |
| Weather | Your Home Assistant weather entity | Optional [Open-Meteo](https://open-meteo.com/) over HTTPS |
| Alarm | Plug-in clock speaker or a mapped Cast speaker | Plug-in clock speaker |
| Dance | Follows a music player's play/stop state | Start and stop from your browser |
| Household events | Optional [air, laundry, welcome and doorbell scenes](home-assistant/README.md) | Local clock controls only |
| Updates | Encrypted ESPHome OTA using the API key | Encrypted ESPHome OTA using a separate device key |

Both editions show the date, English weekday, Moon phase, seconds bar and a skyline with 29 changing windows. Set separate hour and minute colors, rotate the panel, adjust day and night brightness down to 0.1%, and schedule night mode. Choose **Classic** for synchronized crews or **Lively** for staggered starts, idle gestures and different routes.

## A year in the city

<p align="center">
  <img src="media/gallery.gif" width="520" alt="Rain with helmet umbrellas, a worker building a snowman, dancing crews with spotlights and a New Year fireworks display.">
</p>

- Clouds drift with the wind. Rain gear folds away before a climb or a delivery. In snow, a worker builds a snowman.
- Dancers keep a steady 100 BPM, take turns changing the time and walk off when the dance ends. Both microphones stay off.
- Optional fireworks run for the first ten minutes of January 1 in your configured time zone.
- Use **Preview**, **Rain (30s)** or **Snow (30s)** to see the scenes without changing the clock.

Standalone weather is off by default. When enabled on home Wi-Fi the clock sends your chosen coordinates to Open-Meteo. The [free API](https://open-meteo.com/en/terms) is for non-commercial use. Weather data by [Open-Meteo](https://open-meteo.com/) under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/), adapted into pixel animations.

## How the crew works

<p align="center">
  <img src="media/delivery.gif" width="352" alt="Four workers bring four full-size bars to turn the last digit of 14:27 into an eight.">
</p>

- Each changing digit gets one ladder. The upper worker climbs first, followed by the lower worker.
- Each worker carries **one full-size 11×3 bar** at a time. When 7 becomes 8, four workers bring four bars. Helpers take turns at street level.
- Workers reuse bars on their own digit first. They move closer to pass a bar between levels. The 29 → 30 change stays local.
- When the hours have a spare bar and the minutes need one, both workers descend to street level. The bar changes color as it changes hands. In normal forward time the minutes need an extra bar at 59 → 00. The renderer also supports the reverse handoff in simulation.
- The crew plans the transition before the minute changes so the new time is ready on the boundary.

## Try it without hardware

On Linux with a C++17 compiler and FFmpeg, run the following from the repository root.

```bash
bash tools/check.sh
bash tools/demo.sh
bash tools/gallery.sh
```

The tests cover all 1,440 daily minute changes, both directions of the street handoff, the one-bar limit, daylight saving transitions, glyphs, Moon phases and low brightness. The two rendering scripts regenerate the GIFs in [media/](media/). The gallery uses DejaVu Sans Bold from the Linux fonts package.

## Credits

Thanks to **[Peter Cupit (@pcupit)](https://github.com/pcupit)** for the [original SegmentCrew clock](https://github.com/pcupit/SegmentCrew) and the idea of workers moving seven-segment bars. The original targets the Cheap Yellow Display. This version adapts the scene, hardware and controls for a 64×64 RGB matrix.

[Segments.hpp](upstream/Segments.hpp) supplies the seven-segment masks, time formatting and differences. It is included unchanged from [commit 5e6a9a1](https://github.com/pcupit/SegmentCrew/blob/5e6a9a13a7bd1c60a5f2a841078a2b114f2ec6a5/include/Segments.hpp) with the [original MIT license and copyright notice](upstream/LICENSE). This is an independent adaptation.

Built with [ESPHome](https://esphome.io/components/display/hub75/). Hardware details come from [Waveshare](https://docs.waveshare.com/ESP32-S3-RGB-Matrix). The [US Naval Observatory](https://aa.usno.navy.mil/data/MoonPhases) provides the reference dates for the Moon tests.
