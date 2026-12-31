#pragma once
#include <cstdint>
#include "Panel.hpp"

namespace pixel {

// One 2 x 2 TFT cell per logical LED. Internal storage is a 2400-byte
// checksum map and a 1280-byte staging area, independent of frame contents.
class Raster {
  static constexpr int cols = 160, rows = 120;
  static constexpr int tw = 8, th = 4;
  static constexpr int nx = cols / tw, ny = rows / th;
  uint32_t previous_[ny][nx]{};
  uint16_t strip_[cols * 4];
  int sweep_ = 0;
  bool fresh_ = true;

  // FNV-1a over the 64 bytes in one logical 8 x 4 tile, skipping the
  // intervening pixels of neighbouring tiles between scanlines.
  static uint32_t checksum(const uint16_t *src) {
    uint32_t hash = 2166136261u;
    for (int j = 0; j < th; ++j) {
      const auto *line = reinterpret_cast<const unsigned char *>(src + j * cols);
      for (int k = 0; k < int(tw * sizeof(uint16_t)); ++k)
        hash = (hash ^ line[k]) * 16777619u;
    }
    return hash;
  }

  static void expand(const uint16_t *src, int count, uint16_t *dest) {
    auto *lower = dest + count * 2;
    for (int i = 0; i < count; ++i) {
      // Per-channel shifts preserve RGB565 boundaries. At white the LED
      // outputs 100%, 89%, 89%, 45%. Unlit cells show faint blue glass.
      const uint16_t face = src[i] ? src[i] : 0x0021;
      const uint16_t edge = face - ((face >> 3) & 0x18e3);
      dest[i*2] = face;
      dest[i*2+1] = lower[i*2] = edge;
      lower[i*2+1] = (edge >> 1) & 0x7bef;
    }
  }

 public:
  void invalidate() { fresh_ = true; }

  template<class LCD, class Poll>
  void draw(const Panel &c, LCD &lcd, Poll poll) {
    static_assert(sizeof(c.pixels) == cols * rows * sizeof(uint16_t),
                  "Raster expects a 160 x 120 RGB565 panel");
    for (int ty = 0; ty < ny; ++ty) {
      const int y = ty * th;
      const auto *base = c.pixels + y * cols;
      // Repair a missed SPI write or a hash collision within 30 frames.
      const bool full = fresh_ || ty == sweep_;
      int first = nx, last = -1;
      for (int tx = 0; tx < nx; ++tx) {
        const auto hash = checksum(base + tx * tw);
        if (full || hash != previous_[ty][tx]) {
          previous_[ty][tx] = hash;
          if (first == nx) first = tx;
          last = tx;
        }
      }
      if (last < first) {
        poll();
        continue;
      }
      const int x = first * tw, w = (last - first + 1) * tw;
      // Pack 1, 2 or 4 logical rows per transfer. All widths fit in the
      // same buffer and every transfer remains at most eight TFT rows.
      const int batch = w <= cols/4 ? 4 : w <= cols/2 ? 2 : 1;
      for (int dy = 0; dy < th; dy += batch) {
        for (int j = 0; j < batch; ++j)
          expand(base + (dy+j) * cols + x, w, strip_ + j*w*4);
        lcd.stripWindow(x*2, (y+dy)*2, w*2, batch*2, strip_);
        poll();
      }
    }
    if (!fresh_) sweep_ = (sweep_ + 1) % ny;
    fresh_ = false;
  }
};

}  // namespace pixel
