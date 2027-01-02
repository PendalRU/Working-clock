# LED 128 × 128

Four **64 × 64 HUB75E, 1:32 scan** panels make one square clock. One Waveshare ESP32-S3-RGB-Matrix with 32 MB octal flash and 16 MB PSRAM drives the whole chain. The clock renders at 128 × 128, including the workers, street, buildings and weather.

[Home Assistant firmware](../home-assistant-128.yaml) · [Standalone firmware](../standalone-128.yaml) · [Manual setup](../INSTALL.md) · [AI quick install](../INSTALL-AI.md)

## Connect the four panels

Disconnect power before wiring. Follow the [Waveshare wiring instructions](https://docs.waveshare.com/ESP32-S3-RGB-Matrix/Instructions-For-Use) and the ratings printed on your panels. Size the 5 V supply and wiring for all four panels. Each panel needs a power connection. The ribbon cables carry display signals.

1. Choose any corner for panel 1. Connect the controller to its **IN** socket.
2. Run **OUT** from panel 1 to **IN** on panel 2. Repeat for 2 → 3 and 3 → 4, following the perimeter. Leave the final **OUT** free.
3. Pick one of the two firmware files above and follow the [USB installation steps](../INSTALL.md#3-flash-over-usb). The default node is `crew128.local`.

These examples show the view **from the front**, starting at the top left. The numbers always follow cable order.

```text
Clockwise           Counterclockwise

  1 → 2                 1   4
      ↓                 ↓   ↑
  4 ← 3                 2 → 3
```

## Align the image

Open the ESPHome device in Home Assistant or the standalone web page.

1. Start with **Rotation** at 0°. Turn on **Panel test**. It switches off automatically after five minutes.
2. Set **First panel** to the corner occupied by number 1. Choose **Chain direction** to match the cable path from the front.
3. Use **Panel 1 rotation** through **Panel 4 rotation** in 90° steps. The white arrows should point up and the four amber arcs should form one circle in the center.
4. Switch **Panel test** off. Use **Rotation** to turn the finished clock as a whole.

If four copies of the time appear, check that the installed filename ends in `-128.yaml`. For missing quarters, disconnect power and check the first broken link in the chain.

## Flight board

<p align="center">
  <img src="../media/flight-128.gif" width="512" alt="A sample plane flies to Paris while the top of the clock shows 10668 m, 826 km/h, departure from Dublin and a route marker">
</p>

The **Home Assistant** edition can show nearby aircraft. The date and temperature fade out for 14 seconds. Read the top row from left to right.

| Label | Example | Meaning |
|---|---|---|
| **ALT (M)** | 10668 | Barometric altitude in meters |
| **KM/H** | 826 | Speed over the ground in kilometers per hour |
| **FROM** | DUBLIN | Departure city, or the airport code if available. Long names scroll. A missing label appears as two dashes. |

The small gold plane on the line marks the estimated fraction of the trip completed when the flight was detected. The solid line leads from the departure airport to the marker. The dotted line continues toward the destination. The large jet flies behind the digits with **PARIS** above it. Its direction follows the aircraft's track, even when it flies right to left.

Enable **Air traffic → Live** and [install the optional feed](../home-assistant/README.md#live-flyovers). To see the flight board on an existing installation, [update the firmware](../INSTALL.md#wi-fi-updates) and both flight package files. Use `esphome.crew128_flyover_details` for the board. The earlier `esphome.crew128_flyover_to` action still shows the cities alone.

[Try the sample flight](../home-assistant/README.md#try-a-sample-flight) · [Compare all four displays](../README.md#flights-over-your-city)

## Display driver

[display.yaml](display.yaml) drives a single 256 × 64 chain. [QuadLayout.hpp](include/QuadLayout.hpp) maps the 128 × 128 frame into cable order. The RGB888 buffer lives in PSRAM. The display uses a 16 MHz pixel clock, 7-bit linear output and a minimum refresh target of 120 Hz. [QuadColor.hpp](include/QuadColor.hpp) handles LED brightness and color correction.

This build includes [esp-hub75 0.3.5](https://github.com/esphome-libs/esp-hub75) by Stuart Parmenter under its [MIT license](esp-hub75/LICENSE), with modified output-enable pulse timing for the four-panel chain. Keep the entire repository together. The driver path is relative to the generated `.esphome/build/<node>/src` directory. Compile from the repository root with the default ESPHome build location.

Run `bash quad/check.sh` with a C++17 compiler to test mapping, output, color and the clock face without hardware.
