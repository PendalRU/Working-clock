# Home Assistant controls and optional automations

[Installation](../INSTALL.md#home-assistant) · [Dashboard](dashboard.yaml) · [Example package](working_clock.yaml)

Pair your **Home Assistant** build through ESPHome first. The clock reads the weather entity configured in its firmware directly. Choose the [forecast](#forecast-on-demand) and [flight](#live-flyovers) packages independently. Both support all three displays.

The [dashboard](dashboard.yaml) and [household automations](working_clock.yaml) target one LED clock. For **128×128**, replace `segmentcrew_` with `segmentcrew_128_` and `esphome.crew64_` with `esphome.crew128_` in copies of these two files. Change only the prefixes, then check actual IDs. Panel wiring and orientation settings remain on the ESPHome device page. If you have two LED clocks, give each copied automation and script a unique ID and point each dashboard at its own script.

**Pocket Crew** has its own touch controls and a numeric notification action. Use its ESPHome device page and [Pocket Crew actions](../pocket/README.md#automation-actions). The music and Cast sections of the example package can be adapted with `pocket_crew_` and `esphome.crew_cyd_`. Leave out the LED button and air scripts.

## Add the dashboard

1. Open **Settings → Devices & services → ESPHome** and check the clock entities. Search **Developer tools → Actions** for `music_gate`, `show_air` and `doorbell`.
2. In your copy of [dashboard.yaml](dashboard.yaml), match the IDs to the ones Home Assistant actually created. The example uses `switch.segmentcrew_display` and `esphome.crew64_doorbell`. A renamed device or an area prefix can change the IDs. Enable the WiFi signal diagnostic if you want its badge.
3. Create a **new empty dashboard**, then paste the YAML into its raw configuration editor. Replacing an existing dashboard would erase its layout.
4. Turn on **Display** and **Show alerts**, then try **Wash done** in **Preview alerts**. The silent scene should finish after **Alert duration** seconds. **Dismiss all** clears the queue. **Air Check** appears once the optional script below exists.

Use **Weather and air** for an immediate reading, **Weather duration** for the display time and **Knock calibration** to tune double knocks. In **Living city**, toggle **Street traffic** or **Rare visitors** independently. **City preview** and **Event preview** are temporary. Turn on the optional data feeds below for forecasts and real aircraft.

**Board temperature** and **Board humidity** are readings from the LED controller. The air card uses the separate indoor sensor substitutions from your firmware. Use ppm, °C and percent for those inputs. The optional Air Check script below can also convert °F to °C.

### Optional service and download status

The van and truck previews work without a server. For live status, have your own automation call `esphome.crew64_city_status` or `esphome.crew128_city_status` every 30 seconds. Supply both integer fields. Set `down` to the number of unavailable services from 0 to 7, or −1 for unknown. Set `progress` to a download percentage from 0 to 100, or −1 for idle. The report expires after 100 seconds. **Waiting for server** is expected without an active sender.

## Connect events

Make a local copy of [working_clock.yaml](working_clock.yaml). Keep only the scripts and automations you need. Remove any unused triggers, retaining at least one per automation. Replace every occurrence of each relevant `clock_example_*` placeholder. Check the clock IDs and action names here too.

| Example ID or suffix | Use your own |
|---|---|
| `binary_sensor.clock_example_needs_air` | Ventilation request. On shows **Air out**, off shows **Air OK**. Use your existing thresholds and quiet hours. |
| `binary_sensor.clock_example_washer_running` | On starts a wash, off ends it. Use a cycle sensor that stays on through pauses. |
| `binary_sensor.clock_example_dryer_running` | On to off shows **Dryer done**. |
| `binary_sensor.clock_example_door_open` | Open for one minute shows **Door open**. |
| `binary_sensor.clock_example_doorbell` | A momentary doorbell sensor. A rising edge plays the doorbell scene silently. |
| `input_button.clock_example_coming_home` | Pressing the helper shows **Welcome home**. |
| `sensor.clock_example_co2`, `_temperature`, `_humidity` | Readings for **Air Check**, in ppm, °C or °F, and %. The display uses Celsius. |
| `media_player.clock_example_music` | A player with track metadata, such as a Music Assistant player. |
| `media_player.clock_example_speaker_1` through `_4` | Single Cast receivers, one per alarm destination. |

Wash start, dryer finish and door left open also need their **Optional alerts** switches enabled. These automations only read the sensors. The doorbell action never controls a lock or plays a voice announcement.

If you already have automations, you can skip the example triggers and add a single action to an existing rule. For a physical button using a device trigger, add this action to its short-press rule.

```yaml
- action: esphome.crew64_doorbell
```

For other scenes use `button.press` on a clock button, such as `button.segmentcrew_wash_done`. Run `script.working_clock_air_check` on demand. It displays dashes when a reading is invalid or older than 10 minutes for CO₂ or 30 minutes for temperature and humidity. The example threshold of 1200 ppm only changes a display color. Set it to your preference.

### Install the package

Save the edited file beside Home Assistant's `configuration.yaml`. Merge the following lines into the existing `homeassistant:` section, keeping all other settings.

```yaml
homeassistant:
  packages:
    working_clock: !include working_clock.yaml
```

If you already use `packages: !include_dir_named packages`, place only the edited package in that folder and omit the extra include. Keep the dashboard separate. Use **Developer tools → YAML → Check configuration** before restarting Home Assistant. For reversal, remove the include and file, validate again and restart. See [Home Assistant packages](https://www.home-assistant.io/docs/configuration/packages/).

### Music dance

Choose one player. The example looks for a playing music track with a title plus Music Assistant track metadata or a recognized music app and artist. It skips common announcements, alarm clips, muted playback and video. Players with sparse metadata may need a custom filter.

The clock receives only `mode: 1` every five seconds during playback and `mode: 0` on stop. The dance expires after 12 seconds without an update. The fixed 100 BPM animation uses no microphone. For a short silent test run `esphome.crew64_music_gate` once with `mode: 1` while **Music dance** is enabled.

### Google speaker alarm

Leave **Alarm output** on **Clock speaker** unless you have set up and tested Cast.

1. Upload your own one- or two-second chime named `working-clock-chime.mp3` to the root of [Local media](https://www.home-assistant.io/integrations/media_source/). Make sure the [Cast receiver](https://www.home-assistant.io/integrations/cast/) can reach the Home Assistant media URL.
2. In the alarm automation map the **Speaker 1** through **Speaker 4** slots to your receivers. Keep the slot keys even if you customize the selector labels in the firmware. Use individual receivers. Groups can interrupt a busy member even when the group looks idle.
3. Check speaker volume, select **Google speaker**, choose a mapped destination and test a **Once** alarm when it is safe to make sound. **Snooze** waits nine minutes. **Stop** cancels repeats. The clock's local schedule uses the time zone configured in the firmware.

The automation plays the clip at the speaker's existing volume when it reports idle or off. It checks every eight seconds for up to five minutes. It never sends a stop command to unrelated playback. An individual clip already requested can finish after dismissal. A muted, offline or busy receiver, a missed transition during a restart or an unavailable Home Assistant server can result in silence. There is no automatic switch to the board speaker.

## Forecast on demand

The current sky comes from your configured weather entity. For three upcoming forecasts, add [clock_forecast.yaml](clock_forecast.yaml) as a separate [Home Assistant package](https://www.home-assistant.io/docs/configuration/packages/). You can install either feed on its own. Neither depends on the example household automations.

1. In **Developer tools → Actions**, run [weather.get_forecasts](https://www.home-assistant.io/integrations/weather/) with type `hourly` for your weather entity. Check for hourly rows with timestamps, temperatures in °C and conditions. Use that entity for `source` in the package and `weather_entity` in the firmware.
2. Keep the same clocks in **both** the reconnect trigger and the `clocks` list. The example enables the 64×64 LED display. Uncomment your other models and remove unused rows. Check the actual **Now showing** IDs and ESPHome actions. The defaults are listed below.
3. Save the package beside `configuration.yaml`. Merge the following entries for your selected feeds into the existing package configuration. If you already use `!include_dir_named packages`, put only the selected YAML files in that folder instead.

```yaml
homeassistant:
  packages:
    clock_forecast: !include clock_forecast.yaml
    # clock_flights: !include clock_flights.yaml
```

| Hardware | Example entity prefix | Forecast action | Flyover action |
|---|---|---|---|
| LED 64×64 | `segmentcrew` | `esphome.crew64_forecast` | `esphome.crew64_flyover_to` |
| LED 128×128 | `segmentcrew_128` | `esphome.crew128_forecast` | `esphome.crew128_flyover_details` |
| Pocket Crew | `pocket_crew` | `esphome.crew_cyd_forecast` | `esphome.crew_cyd_flyover` |

Check the configuration before restarting Home Assistant. Run **Working Clock forecast** once and inspect the clock's **Forecast data** diagnostic. Double knock the LED enclosure with knock detection enabled, or double tap the Pocket touchscreen. During a ringing alarm this gesture snoozes the alarm. From Home Assistant use **City preview → Weather and air** on LED or press **Weather and air** on Pocket.

**What appears.** The current conditions and the next three local times from 08:00, 14:00 and 20:00. At 15:00 you get this evening, tomorrow morning and tomorrow afternoon. Set the same time zone on the firmware and Home Assistant. This version expects whole-hour UTC offsets and forecasts on exact hours. The package refreshes every 15 minutes and on reconnect. After 90 minutes without updates, the clock drops the cached outlook. Missing slots show dashes. Set **Weather duration** to 5–60 seconds.

## Live flyovers

[Watch the four animations](../README.md#flights-over-your-city) · [Send a local example](#try-a-sample-flight)

The same nearby flight can appear on every available clock. A jet and its destination pass behind the digits for 14 seconds. The actual ground track sets the direction. Tracks of 0–179° fly right and 180–359° fly left. The colors are decorative.

| Screen | What you see above the time | Action |
|---|---|---|
| [LED 64 × 64](../media/flight-64.gif) | Temperature and departure city. **FROM** appears if it fits. | `esphome.crew64_flyover_to` |
| [LED 128 × 128](../quad/README.md#flight-board) | Altitude in meters, ground speed in km/h, departure city or airport code and a route progress marker. | `esphome.crew128_flyover_details` |
| [Pocket Crew](../pocket/README.md#flights-on-the-touch-lcd) | Temperature, weekday and departure city. A long name can use the weekday space. | `esphome.crew_cyd_flyover` |

On the **128 × 128** board, the marker estimates trip progress from two straight-line distances, departure to aircraft and aircraft to destination. It shows the first distance as a fraction of their sum. The reading stays fixed during the animation. The two smaller displays keep the calendar if the origin label is unavailable.

### Set up nearby flights

This optional feed uses Home Assistant's [Shell Command](https://www.home-assistant.io/integrations/shell_command/) integration and Python 3 on Linux. It needs no long-lived Home Assistant token or additional Python packages. Review [clock_flights.py](clock_flights.py) before installing it. A shell command runs with Home Assistant's permissions, including root inside the Home Assistant OS container.

1. Place `clock_flights.py` beside `configuration.yaml`, even if you have a separate packages folder. The Home Assistant runtime needs `python3` on its path, a writable configuration directory and outbound HTTPS. The helper uses only the standard library.
2. In [clock_flights.yaml](clock_flights.yaml), keep one `clocks` row per installed device. Use the prefix before `_now_showing` in each sensor ID. Check that the other entities use the same prefix. For individually renamed entities, adapt the corresponding template lookups. Keep `pocket: true` only for Pocket Crew.
3. [Install the package](#forecast-on-demand) using the `clock_flights` include. You can omit `clock_forecast` if you only want aircraft. Enable **Air traffic → Live** on LED or **Air traffic** on Pocket. The automation checks every two minutes. It skips busy, sleeping, unavailable and disabled screens. The default `radius_km` is 20, adjustable from 1 to 50. One regional query serves all eligible clocks.
4. For a live check, run **Working Clock live flights**. It sends a 14-second animation only when a nearby aircraft has a plausible route with a readable destination. An empty sky is normal. Disable this automation to stop polling entirely.

**Upgrading a four-panel clock?** Update the [128 × 128 Home Assistant firmware](../home-assistant-128.yaml), then replace both flight files together and reapply your entity names, installed models and radius. Set the 128 × 128 row's `send` to `esphome.crew128_flyover_details`. The [action template](https://www.home-assistant.io/docs/automation/action/#setting-targets-and-options-with-a-template) sends the three extra fields only to actions ending in `_flyover_details`. For an older build or to keep the original city labels, use `esphome.crew128_flyover_to` instead. Keep just one row for that clock.

### Try a sample flight

You can test the display before installing the live package. On a paired Home Assistant clock, turn on **Display**, **Animation** and **Air traffic** (**Live** on LED). On Pocket Crew, also turn on **Screen backlight**. Wait for **Now showing → Clock** outside the night schedule.

Open **Developer tools → Actions** in Home Assistant and switch to YAML. On the 128 × 128 display, run this example once. Substitute your device's actual action name if you changed the node name.

```yaml
action: esphome.crew128_flyover_details
data:
  origin: DUBLIN
  city: PARIS
  heading: 127
  paint: 10
  altitude_m: 10668
  speed_kmh: 826
  progress_pct: 59
```

For **LED 64 × 64**, use the shorter example below. For **Pocket Crew**, change only the action to `esphome.crew_cyd_flyover`. The same four fields work with `esphome.crew128_flyover_to`.

```yaml
action: esphome.crew64_flyover_to
data:
  origin: DUBLIN
  city: PARIS
  heading: 127
  paint: 10
```

These actions draw a sample locally without requesting flight data. **Now showing** changes to **Flyover**, then back to **Clock**. On the larger panel and Pocket Crew the jet can wait for another sky animation to finish. Try `heading: 307` for the reverse direction or `paint` from 0 to 15 for another color scheme.

### Why the sky can stay clear

The helper looks at up to three nearby aircraft with recent positions and airline-style callsigns. It skips positions older than 25 seconds, unknown destinations, implausible routes and aircraft or callsigns already selected within the last hour. Coverage varies and route records can be outdated. A flight can cross the search area between checks.

**Data sent.** The local command receives the center of `zone.home` rounded to two decimal places. [adsb.lol](https://api.adsb.lol/docs) receives a broader region centered on a two-degree grid. The helper checks distance locally, then sends up to three public callsigns per poll to [ADSBDB](https://www.adsbdb.com/) for destinations. Both services see your network's public IP. Review their usage terms before enabling the feed. A rate limit or unavailable provider can delay or skip a flight. The helper stores retry times and one-hour digests for duplicate suppression in `.working-clock-flights.json` beside a lock file. No flight history or coordinates are stored in that cache.

To remove either feed, disable its automation, remove that package include, check configuration and restart Home Assistant. For flights, also remove the helper and its two hidden files. Run `python3 -IB home-assistant/test_feeds.py` from the repository root for offline fixture and template tests with Jinja2 and PyYAML.
