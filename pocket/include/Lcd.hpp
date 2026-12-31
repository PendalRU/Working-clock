#pragma once
#include <cstddef>
#include <cstdint>
#include <cstring>
#include "driver/gpio.h"
#include "driver/ledc.h"
#include "driver/spi_master.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

namespace pixel {

// CYD 2.8" ST7789V, landscape rotation 1. Keep this
// object in internal static memory. A single task owns both SPI and D/C.
class Lcd {
  static constexpr int width = 320, height = 240;
  static constexpr gpio_num_t dc = GPIO_NUM_2;
  static constexpr auto speed = LEDC_LOW_SPEED_MODE;
  static constexpr auto channel = LEDC_CHANNEL_0;
  static constexpr auto timer = LEDC_TIMER_0;
  spi_device_handle_t dev_ = nullptr;
  int level_ = 0;
  // Four physical rows fit into one DMA descriptor. Reuse this memory for
  // larger windows in batches, without changing the caller's RGB565 data.
  alignas(4) uint16_t wire_[width * 4];

  static bool backlight() {
    ledc_timer_config_t t{};
    t.speed_mode = speed;
    t.timer_num = timer;
    t.duty_resolution = LEDC_TIMER_12_BIT;
    t.freq_hz = 4000;
    t.clk_cfg = LEDC_AUTO_CLK;
    if (ledc_timer_config(&t) != ESP_OK) return false;
    ledc_channel_config_t c{};
    c.gpio_num = GPIO_NUM_21;
    c.speed_mode = speed;
    c.channel = channel;
    c.timer_sel = timer;
    c.duty = 0;
    return ledc_channel_config(&c) == ESP_OK;
  }

  bool send(bool data, const void *buf, size_t bytes) {
    spi_transaction_t t{};
    t.length = bytes * 8;
    if (bytes <= sizeof(t.tx_data)) {
      t.flags = SPI_TRANS_USE_TXDATA;
      std::memcpy(t.tx_data, buf, bytes);
    } else {
      // The only longer register writes are the two 14-byte gamma curves.
      if (buf != wire_) std::memcpy(wire_, buf, bytes);
      t.tx_buffer = wire_;
    }
    return gpio_set_level(dc, data) == ESP_OK &&
           spi_device_polling_transmit(dev_, &t) == ESP_OK;
  }

  bool reg(uint8_t code, const uint8_t *args = nullptr, size_t size = 0) {
    return send(false, &code, 1) && (!size || send(true, args, size));
  }

  bool setupPanel() {
    // Match the glass voltage, gamma and porch profile used by the
    // working TFT_eSPI 2.5.43 ST7789 build. This board lacks a reset pin.
    struct Step { uint8_t code, count, pause_ms, data[14]; };
    static constexpr Step init[] = {
      {0x01,0,150,{}}, {0x11,0,120,{}}, {0x13,0,0,{}},
      {0x36,1,0,{0x08}}, {0xb6,2,0,{0x0a,0x82}},
      {0xb0,2,0,{0x00,0xe0}}, {0x3a,1,10,{0x55}},
      {0xb2,5,0,{0x0c,0x0c,0x00,0x33,0x33}}, {0xb7,1,0,{0x35}},
      {0xbb,1,0,{0x28}}, {0xc0,1,0,{0x0c}}, {0xc2,2,0,{0x01,0xff}},
      {0xc3,1,0,{0x10}}, {0xc4,1,0,{0x20}}, {0xc6,1,0,{0x0f}},
      {0xd0,2,0,{0xa4,0xa1}},
      {0xe0,14,0,{0xd0,0,2,7,10,0x28,0x32,0x44,0x42,6,0x0e,0x12,0x14,0x17}},
      {0xe1,14,0,{0xd0,0,2,7,10,0x28,0x31,0x54,0x47,0x0e,0x1c,0x17,0x1b,0x1e}},
      {0x21,0,0,{}}, {0x2a,4,0,{0,0,0,239}}, {0x2b,4,120,{0,0,1,63}},
      {0x29,0,120,{}}, {0x20,0,0,{}}, {0x36,1,0,{0x68}} // INVOFF, MX|MV|BGR
    };
    for (const auto &step : init) {
      if (!reg(step.code, step.data, step.count)) return false;
      if (step.pause_ms) vTaskDelay(pdMS_TO_TICKS(step.pause_ms) + 1);
    }
    return true;
  }

  bool range(uint8_t op, int origin, int extent) {
    const int last = origin + extent - 1;
    const uint8_t bytes[] = {uint8_t(origin >> 8), uint8_t(origin),
                             uint8_t(last >> 8), uint8_t(last)};
    return reg(op, bytes, sizeof(bytes));
  }

 public:
  bool begin() {
    if (dev_) return true;
    if (!backlight() || gpio_set_direction(dc, GPIO_MODE_OUTPUT) != ESP_OK) return false;
    spi_bus_config_t bus{};
    bus.mosi_io_num = GPIO_NUM_13;
    bus.miso_io_num = GPIO_NUM_12;
    bus.sclk_io_num = GPIO_NUM_14;
    bus.quadwp_io_num = bus.quadhd_io_num = -1;
    bus.data4_io_num = bus.data5_io_num = bus.data6_io_num = bus.data7_io_num = -1;
    bus.max_transfer_sz = sizeof(wire_);
    if (spi_bus_initialize(SPI2_HOST, &bus, SPI_DMA_CH_AUTO) != ESP_OK) return false;
    spi_device_interface_config_t dev{};
    dev.mode = 3;
    dev.clock_speed_hz = 27000000;
    dev.spics_io_num = GPIO_NUM_15;
    dev.queue_size = 1;
    dev.flags = SPI_DEVICE_HALFDUPLEX | SPI_DEVICE_NO_DUMMY;
    if (spi_bus_add_device(SPI2_HOST, &dev, &dev_) == ESP_OK && setupPanel()) return true;
    if (dev_) spi_bus_remove_device(dev_);
    dev_ = nullptr;
    spi_bus_free(SPI2_HOST);
    return false;
  }

  bool flipped_=false;
  bool rotate(bool flipped){
    if(!dev_||flipped_==flipped)return false;
    const uint8_t rot=flipped?0xa8:0x68;
    if(!reg(0x36,&rot,1))return false;
    flipped_=flipped;
    return true;
  }
  void brightness(int pct) {
    pct = pct < 0 ? 0 : pct > 1000 ? 1000 : pct;
    if (!dev_ || pct == level_) return;
    if (ledc_set_duty(speed, channel, (4095 * pct + 500) / 1000) == ESP_OK &&
        ledc_update_duty(speed, channel) == ESP_OK) level_ = pct;
  }

  // Packed native-endian RGB565. A window is complete before this returns.
  void stripWindow(int x, int y, int w, int h, const uint16_t *packed) {
    if (!dev_ || !packed || w <= 0 || w > width || h <= 0 || h > 8 ||
        x < 0 || y < 0 || x > width - w || y > height - h) return;
    if (spi_device_acquire_bus(dev_, portMAX_DELAY) != ESP_OK) return;
    while (h > 0) {
      const int rows = h > 4 ? 4 : h;
      if (!range(0x2a, x, w) || !range(0x2b, y, rows) || !reg(0x2c)) break;
      const int count = rows * w;
      for (int i = 0; i < count; ++i) wire_[i] = __builtin_bswap16(packed[i]);
      if (!send(true, wire_, count * 2)) break;
      packed += count;
      h -= rows;
      y += rows;
    }
    spi_device_release_bus(dev_);
  }

  void strip(int y, int h, const uint16_t *pixels) {
    stripWindow(0, y, width, h, pixels);
  }
};

}  // namespace pixel
