# Optional live flights for Frame Rust on Windows

The standard wallpaper includes a sample flight. To see it offline, choose
**Scene → Flight · example**. Return to **Automatic** for the clock.

Live flights require a custom Windows x64 worker for
[Frame Rust v3.8.0](https://github.com/aliumutidiz/frame-rust/releases/tag/v3.8.0).
The worker runs inside Frame Rust. You can close PowerShell after setup.
Wallpaper Engine and browser previews support the example only.

## 1. Prepare the location

Use Python 3.10 or newer. From the Working Clock repository root in PowerShell,
run this command with the **latitude and longitude of a public city centre**
in decimal degrees. The example uses London. West and south are negative.

```powershell
py -3 desktop/air/prepare.py 51.5074 -0.1278
```

This offline step leaves the original wallpaper untouched. It creates
`build/desktop/Clock` with a local centre rounded to two decimal places and
`build/desktop/Working-Clock.patch` with a region rounded to one decimal place.
The generated project, patch and compiled worker contain location information. Keep these
personal builds local. The script refuses to overwrite an existing
`build/desktop`. Move it aside before preparing another city.

## 2. Build the matching worker

Install Git for Windows, stable Rust for **x86_64-pc-windows-msvc**, and the
Visual Studio C++ build tools with a Windows SDK. See the upstream
[Windows build instructions](https://github.com/aliumutidiz/frame-rust/blob/0ac10edc6873ac75081d753391df24d8c05cacb0/docs/BUILDING.md).
Continue in the same PowerShell window. Stop if any command fails.

```powershell
Set-Location build/desktop
git clone --branch v3.8.0 --depth 1 -c core.autocrlf=false https://github.com/aliumutidiz/frame-rust.git
Set-Location frame-rust
if ((git rev-parse HEAD) -ne '0ac10edc6873ac75081d753391df24d8c05cacb0') { throw 'Unexpected Frame Rust version' }
git apply --check ../Working-Clock.patch
git apply ../Working-Clock.patch
cargo build --locked --release -p frame-tools
```

1. Extract the **Windows portable ZIP** from the v3.8.0 release into a new
   folder. Keep the original ZIP as a backup.
2. Exit any running copy of Frame Rust from its tray menu. Copy
   `target\release\frame-tools.exe` from the build directory into the portable
   folder's `bin` directory, replacing its worker. Leave `libmpv-2.dll` in place.
3. Run `frame-rust.exe` from that portable folder. Choose **Import → Import
   Folder** and select the generated **build/desktop/Clock** folder containing
   `project.json`. Keep that folder in its permanent location.
4. In **Installed**, double-click **Working Clock · River District**.
   Under **Street life**, choose **Scene → Automatic** and turn on
   **Live flights**. The switch starts off. Use **Flight board X** and
   **Flight board Y** to move the board.

If the switch is missing, check which Clock folder you imported. An engine
update may replace the custom worker. To undo the change, close Frame Rust,
restore the stock portable copy and import the original `desktop/Clock` folder.

To check the worker separately, open PowerShell in the portable folder and
run the following command with the full path of your generated Clock folder.
It makes one request for regional data and reports the snapshot age and
aircraft count. It does not show a test plane.

```powershell
& '.\bin\frame-tools.exe' --working-clock-check 'C:\path\to\Working-clock\build\desktop\Clock'
```

## What goes online

- With live flights enabled, the worker requests a regional aircraft snapshot
  from [adsb.fi](https://github.com/adsbfi/opendata) over HTTPS. The request
  contains the one-decimal coordinates. Each running worker checks at most
  once per 120 seconds and backs off on provider errors.
- The wallpaper filters the snapshot locally to a 20 km radius. For up to
  three eligible public callsigns per check, it asks
  [ADSBDB](https://www.adsbdb.com/) for the route over HTTPS. Providers can
  see the requesting IP. The wallpaper keeps flight data in memory.
- A flight appears for 14 seconds only when recent position data and a
  plausible destination are available. Missing coverage, duplicate flights
  and quiet skies can leave the board empty. Progress and travel times are
  estimates for decoration. Use the data for personal, non-commercial
  display and follow the providers' terms.
- Turn off **Live flights** to stop future checks. Live weather has its own
  city setting. Changing that city leaves the flight region unchanged.

## Source and licence

The [source patch template](Working-Clock.patch.in) modifies
[Frame Rust by Ali Umut İdiz and contributors, commit
0ac10ed](https://github.com/aliumutidiz/frame-rust/tree/0ac10edc6873ac75081d753391df24d8c05cacb0).
The worker and patch are GPL-3.0-only. See the [upstream licence](LICENSE) and
[third-party notices](https://github.com/aliumutidiz/frame-rust/blob/0ac10edc6873ac75081d753391df24d8c05cacb0/THIRD_PARTY_NOTICES.txt).
