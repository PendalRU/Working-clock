# Home Assistant controls and optional automations

[Installation](../INSTALL.md#home-assistant) · [Dashboard](dashboard.yaml) · [Example package](working_clock.yaml)

Pair the **Home Assistant** firmware through ESPHome first. The clock reads the weather entity in `home-assistant.yaml` directly. The clock speaker, weather, night schedule and fireworks work without this package.

## Add the dashboard

1. Open **Settings → Devices & services → ESPHome** and check the clock entities. Search **Developer tools → Actions** for `music_gate`, `show_air` and `doorbell`.
2. In your copy of [dashboard.yaml](dashboard.yaml), match the IDs to the ones Home Assistant actually created. The example uses `switch.segmentcrew_display` and `esphome.crew64_doorbell`. A renamed device or an area prefix can change the IDs. Enable the WiFi signal diagnostic if you want its badge.
3. Create a **new empty dashboard**, then paste the YAML into its raw configuration editor. Replacing an existing dashboard would erase its layout.
4. Turn on **Display** and **Show alerts**, then try **Wash done** in **Preview alerts**. The silent scene should finish after **Alert duration** seconds. **Dismiss all** clears the queue. **Air Check** appears once the optional script below exists.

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
