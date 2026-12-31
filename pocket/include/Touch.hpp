#pragma once
#include <stdint.h>
#ifdef ESP_PLATFORM
#include "driver/gpio.h"
#include "esp_rom_sys.h"
#endif

namespace pixel {

// CYD 2.8" XPT2046. All coordinates and pressure values are raw ADC units.
// No screen calibration is needed for a double tap anywhere on the panel.
class Touch {
 public:
  uint16_t pressure = 0, x = 0, y = 0;
  bool down = false, irqLow = false;
  uint32_t taps = 0, doubles = 0;

  // Sample often. Confirm both releases so a held stylus or a noisy edge
  // cannot retrigger the weather card. Unsigned intervals survive wrap.
  bool sample(uint32_t now, uint16_t z, uint16_t rawX, uint16_t rawY) {
    pressure = z;
    if (z >= press) {
      x = rawX;
      y = rawY;
    }
    if (!down) {
      if (!rising && armed && now - lastUp > maxGap) armed = false;
      if (z < press) {
        rising = false;
        return false;
      }
      if (!rising) {
        rising = true;
        start = now;
        return false;
      }
      if (now - start < 8) return false;
      rising = false;
      down = true;
      dragged = false;
      originX = x;
      originY = y;
    }
    if (z > release) {
      falling = false;
      if (z >= press && far(x, y, originX, originY, 560)) dragged = true;
      return false;
    }
    if (!falling) {
      falling = true;
      stop = now;
      return false;
    }
    if (now - stop < 24) return false;
    falling = down = false;
    const uint32_t duration = stop - start;
    if (dragged || duration > 380) {
      armed = false;
      return false;
    }
    if (duration < 16 || (armed && start - lastUp < 46)) return false;
    ++taps;
    if (armed && start - lastUp <= maxGap && !far(x, y, lastX, lastY, 920)) {
      armed = false;
      ++doubles;
      return true;
    }
    armed = true;
    lastUp = stop;
    lastX = x;
    lastY = y;
    return false;
  }

#ifdef ESP_PLATFORM
  bool begin() {
    gpio_config_t cfg{};
    cfg.mode = GPIO_MODE_INPUT;  // 36 and 39 have no internal pull-ups.
    cfg.pin_bit_mask = (1ULL << miso) | (1ULL << irq);
    if (gpio_config(&cfg) != ESP_OK) return false;
    gpio_set_level(cs, 1);
    gpio_set_level(sclk, 0);
    gpio_set_level(mosi, 0);
    cfg.mode = GPIO_MODE_OUTPUT;
    cfg.pin_bit_mask = (1ULL << cs) | (1ULL << sclk) | (1ULL << mosi);
    if (gpio_config(&cfg) != ESP_OK) return false;
    // Return the controller to pen-detect mode even after a warm reset.
    gpio_set_level(cs, 0);
    convert(0x90);
    gpio_set_level(cs, 1);
    ready = true;
    return true;
  }

  bool poll(uint32_t now) {
    if (!ready || now - sampled < 6) return false;
    irqLow = !gpio_get_level(irq);
    // Also probe with IRQ high in case PENIRQ is not routed on a clone.
    if (!irqLow && !down && !rising && now - sampled < 24) return false;
    sampled = now;
    gpio_set_level(cs, 0);
    const int z1 = convert(0xb1);
    const int z2 = convert(0xc1);
    // Reject rails from an open or shorted data line.
    int z = (z1 > 0 && z2 >= z1 && z2 < 4095) ? 4095 + z1 - z2 : 0;
    uint16_t rx = x, ry = y;
    if (z >= press) {
      // Discard the first position conversion while the panel settles.
      convert(0xd1);
      const uint16_t a = convert(0xd1), b = convert(0xd1), c = convert(0xd1);
      const uint16_t d = convert(0x91), e = convert(0x91), f = convert(0x90);
      rx = median(a, b, c);
      ry = median(d, e, f);
      if (rx == 0 || ry == 0 || rx == 4095 || ry == 4095) z = 0;
    } else {
      convert(0x90);  // PD=00 on the last transfer restores PENIRQ.
    }
    gpio_set_level(cs, 1);
    return sample(now, z, rx, ry);
  }
#endif

 private:
  uint16_t press=240,release=110;
 public:
  bool gestures=true;
  void setSensitivity(int mode) {
    press=mode==0?130:mode==2?425:240;
    release=mode==0?64:mode==2?180:110;
    gestures=mode!=3;
  }
 private:
  static constexpr uint32_t maxGap = 520;
  bool armed = false, rising = false, falling = false, dragged = false;
  uint32_t start = 0, stop = 0, lastUp = 0;
  uint16_t originX = 0, originY = 0, lastX = 0, lastY = 0;
  static bool far(int ax, int ay, int bx, int by, int radius) {
    const int dx = ax - bx, dy = ay - by;
    return dx * dx + dy * dy > radius * radius;
  }

#ifdef ESP_PLATFORM
  bool ready = false;
  uint32_t sampled = 0;
  static constexpr gpio_num_t cs = GPIO_NUM_33, sclk = GPIO_NUM_25;
  static constexpr gpio_num_t mosi = GPIO_NUM_32, miso = GPIO_NUM_39, irq = GPIO_NUM_36;
  static uint16_t median(uint16_t a, uint16_t b, uint16_t c) {
    if (a > b) { const auto tmp = a; a = b; b = tmp; }
    return c < a ? a : c > b ? b : c;
  }

  // Dedicated touch pins, software SPI mode 0. No changes to TFT/SD buses.
  static uint16_t convert(uint8_t command) {
    for (uint8_t mask = 0x80; mask; mask >>= 1) {
      gpio_set_level(mosi, (command & mask) != 0);
      esp_rom_delay_us(1);
      gpio_set_level(sclk, 1);
      esp_rom_delay_us(1);
      gpio_set_level(sclk, 0);
    }
    gpio_set_level(mosi, 0);
    uint16_t value = 0;
    for (int bit = 0; bit < 16; ++bit) {
      esp_rom_delay_us(1);
      gpio_set_level(sclk, 1);
      esp_rom_delay_us(1);
      value = (value << 1) | gpio_get_level(miso);
      gpio_set_level(sclk, 0);
    }
    return (value >> 3) & 0x0fff;
  }
#endif
};
}  // namespace pixel
