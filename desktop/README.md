# River District · Windows live wallpaper

[Working Clock](../README.md) · [Download ZIP](https://github.com/PendalRU/Working-clock/archive/refs/heads/main.zip) · [Wallpaper Engine](#wallpaper-engine) · [Frame Rust](#frame-rust) · [Settings](#settings)

![Workers change the time above the ferry at sunset](Clock/preview.png)

The workers follow your PC clock. On a wider monitor the city extends to either side. Move the time across the screen and nearby depots give the crew a shorter walk to the ladders.

## Start here

1. Download and **extract** the repository ZIP. Open the extracted folder, then `desktop`.
2. Keep the **[Clock](Clock)** folder together. It contains `index.html`, `project.json`, the preview and all the artwork and scripts. Double-click `Clock/index.html` to try it in a current desktop browser. Click **Settings** or the time.
3. Pick one engine below. The standard wallpaper runs offline with no build tools, server, accounts for data feeds or ESP32. Use one wallpaper engine at a time on the same display.

## Wallpaper Engine

1. Open **Wallpaper Editor** in Wallpaper Engine. Choose **Create Wallpaper** and select `desktop\Clock\index.html`. Use a **Web** project. The editor copies the contents of the folder containing that file. [Official web wallpaper guide](https://docs.wallpaperengine.io/en/web/first/gettingstarted.html).
2. Name the project **Working Clock · River District**. Save it and choose **File → Apply Wallpaper**. You can use it locally without uploading anything to Steam Workshop.
3. Check the wallpaper properties. If the editor created a fresh project without the supplied controls, click the time on the desktop to open the built-in panel. The on-screen keyboard lets you enter a city with the mouse.

**Optional native controls.** If the library is missing the settings, choose **Edit → Open in Explorer** in the editor. Save, exit Wallpaper Engine and back up the imported `project.json` outside the project.

1. Open [Controls.html](Controls.html) from the extracted `desktop` folder in your browser. Select the imported `project.json` or its backup copy. The tool works offline and only reads the file you choose.
2. Confirm the displayed name and download the updated file. Place it in the imported folder as `project.json`. Check that Windows did not add a number to the filename.
3. Reopen Wallpaper Engine and select the project. To undo, exit and restore your backup. [Wallpaper Engine user properties](https://docs.wallpaperengine.io/en/web/customization/properties.html).

## Frame Rust

1. Get the Windows x64 portable ZIP from [Frame Rust v3.8.0](https://github.com/aliumutidiz/frame-rust/releases/tag/v3.8.0) and extract the whole application. Keep its `bin` folder. This is the engine version targeted by this project.
2. Place the wallpaper's **Clock** folder in a permanent location. Open `frame-rust.exe`, choose **Import → Import Folder** and select **Clock** itself. The selected folder must contain `project.json` and `index.html` directly.
3. Double-click **Working Clock · River District** under **Installed**. Select the wallpaper to adjust its properties. If they are missing, check the selected folder and rescan the library.

## Settings

| To try | Where to look |
|---|---|
| Move the time clear of icons | **Layout → Clock X / Clock Y**. **Taskbar space** raises the pavement. |
| See the street at dusk | **Sky → Light → Sunset**. Return to **Local time** for the day/night cycle. |
| Try an aircraft | **Street life → Scene → Flight · example**. A 14-second sample runs from Dublin to Paris. **Flight board X / Y** position the board independently of the clock. |
| Watch the residents | **Scene → Automatic** and **Visitors → Every 2–5 min**. Choose **Showreel** to cycle through examples. |
| Try a particular scene | Choose one of **48 previews** in **Scene**. Some demonstrate a specific time or sample data. Restore **Automatic** and leave **Showreel** to resume normal operation. |
| Reduce load | Set **Frame limit** to **20 fps** or **15 fps**, then try **City detail → Medium**. **Classic** uses the simplest skyline. Host frame caps also apply. |

On a 7680 × 2160 monitor, start with **Ultra**, **Pixel scale 100%** and the engine at full resolution. The 2560 × 720 art grid then maps each pixel to a 3 × 3 square. [View the 32:9 panorama](../media/river-district.png).

<details>
<summary>Watch a 21-second rooftop scene on a 32:9 desktop (animated GIF, brief flashes)</summary>

![The two visitors fight over the central roofs while the ferry passes beneath the bridge on the right](../media/river-stage.gif)

The clock is positioned on the right in this example. The fight stays in the city centre. On narrower screens you can see the visitors through the open span of the bridge.

</details>

## Flights over River District

![A pixel airliner flies behind the clock over the river. Its destination follows the plane while the full flight board stays in the corner.](../media/flight-desktop.gif)

**Street life → Scene → Flight · example** plays Dublin → Paris offline. The jet crosses the screen in 14 seconds. Its lights blink, two trails fade behind it and **PARIS** travels above the fuselage. Select **Automatic** to return to the normal city.

![The full DEMO board for EIN524, Dublin to Paris, with a marker at 59 percent and 318 km remaining](../media/flight-board.png)

On **Ultra**, the full board has room for the callsign, airline, aircraft type and registration. The airport codes and cities flank an estimated route position. The bottom row shows altitude, ground speed, track and estimated times. The marker holds its position for the whole pass. Lower detail settings and smaller layouts use a compact board. Move the board with **Flight board X / Y** if it covers the clock or a desktop icon.

[Read the sample board](../README.md#desktop--river-district) · [Enable live aircraft on Frame Rust](air/README.md)

## What connects to the internet?

- **Default** — The clock and scene previews use local files. Household notifications, the download truck, alarm cards and sample flights demonstrate the animations with example data. They do not monitor your PC or connect to Home Assistant.
- **Weather → Live by city** — Enter a town. [Open-Meteo](https://open-meteo.com/) receives the search name and coordinates rounded to two decimals. The wallpaper uses the first match and refreshes current conditions about every 15 minutes. If unavailable, it can reuse the last reading for up to an hour, then falls back to local weather animation. Choose **Passing clouds** to stop requests.
- **Optional live flights** — The stock engines include the offline flight example. [Build the optional Frame Rust extension](air/README.md) for nearby aircraft. The custom worker runs inside Frame Rust. No separate flight launcher is needed.
- **Dance → Music player** uses playback metadata where available. Host support varies. **Always** runs the animation independently. The wallpaper never records audio.

## Update or remove

Close the engine and back up your installed wallpaper first. For Frame Rust, keep the same folder path. For Wallpaper Engine, use the editor's copy and preserve its project metadata. Replace the artwork and scripts together, then reload the wallpaper. If using the optional flight extension, regenerate the matching location settings before replacing the folder. To undo an update, restore the backup at the same path. To remove the wallpaper, switch to another wallpaper first and remove this project from your engine's library.

[Artwork, acknowledgements and data credits](Clock/CREDITS.txt) · [Worker source, build and licence](air/README.md#source-and-licence)
