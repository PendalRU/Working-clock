#include "Scene.hpp"
#include "Raster.hpp"
#include <algorithm>
#include <array>
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <numeric>
#include <random>
#include <string_view>
#include <vector>

namespace {
constexpr int width = 320, height = 240;
using Screen = std::array<uint16_t, width * height>;

// Model the persistent TFT memory, including pixels skipped by partial writes.
struct Tft {
  Screen pixels{};
  int windows = 0, bytes = 0;
  void stripWindow(int x, int y, int w, int h, const uint16_t *src) {
    assert(src && w > 0 && h > 0 && h <= 8);
    assert(x >= 0 && y >= 0 && x + w <= width && y + h <= height);
    ++windows;
    bytes += w * h * 2;
    for (int j = 0; j < h; ++j)
      std::copy_n(src + j*w, w, pixels.begin() + (y+j)*width + x);
  }
};

// Define RASTER_NATIVE_ONLY to run the same benchmark on the earlier driver.
#ifndef RASTER_NATIVE_ONLY
struct Dma : Tft {
  std::array<uint16_t, pixel::Raster::stripPixels> buffers[2];
  int next = 0, pending = -1, finishes = 0;
  int x = 0, y = 0, w = 0, h = 0;
  int failAfter = -1;
  bool failFinish = false;

  uint16_t *nextStrip() {
    assert(next != pending);
    return buffers[next].data();
  }
  // Read only when the following strip has been prepared. On the last
  // transfer this must happen in finish(). Bytes arrive most significant first.
  void commit() {
    if (pending < 0) return;
    auto &data = buffers[pending];
    for (int i = 0; i < w*h; ++i) data[i] = uint16_t(data[i] << 8 | data[i] >> 8);
    stripWindow(x, y, w, h, data.data());
    pending = -1;
  }
  bool submit(int left, int top, int cols, int rows) {
    commit();
    if (windows == failAfter) return false;
    assert(cols > 0 && rows > 0 && cols*rows <= pixel::Raster::stripPixels);
    x = left; y = top; w = cols; h = rows;
    pending = next;
    next ^= 1;
    return true;
  }
  bool finish() {
    ++finishes;
    if (failFinish) {
      pending = -1;
      return false;
    }
    commit();
    return true;
  }
  bool frame(pixel::Raster &raster, const pixel::Panel &panel) {
    windows = bytes = finishes = 0;
    int polls = 0;
    const bool success = raster.stream<true>(panel, *this, [&] { ++polls; });
    assert(finishes == 1 && pending == -1 && polls > 0);
    return success;
  }
};
#endif

// Full-frame reference. Compute each RGB channel independently of the
// packed-bit arithmetic, tile selection and transfer order in Raster.
void reference(const pixel::Panel &panel, Screen &out) {
  for (int y = 0; y < height/2; ++y) {
    for (int x = 0; x < width/2; ++x) {
      const auto raw = panel.pixels[y*(width/2) + x];
      const uint16_t face = raw ? raw : 0x0021;
      auto edge = [](int v) { return v - v/8; };
      const int r = edge(face >> 11), g = edge((face >> 5) & 63), b = edge(face & 31);
      const int i = 2*y*width + 2*x;
      out[i] = face;
      out[i+1] = out[i+width] = (r << 11) | (g << 5) | b;
      out[i+width+1] = (r/2 << 11) | (g/2 << 5) | (b/2);
    }
  }
}

struct Test {
  pixel::Panel panel;
  pixel::Raster raster;
  Tft lcd;
  Screen expected;
#ifndef RASTER_NATIVE_ONLY
  Dma wire;
  pixel::Raster streamed;
#endif

  void corrupt() {
    for (auto &p : lcd.pixels) p ^= 0xffff;
#ifndef RASTER_NATIVE_ONLY
    wire.pixels = lcd.pixels;
#endif
  }

  void draw(bool check = true) {
    lcd.windows = lcd.bytes = 0;
    int polls = 0;
    raster.draw(panel, lcd, [&] { ++polls; });
    assert(polls > 0);
#ifndef RASTER_NATIVE_ONLY
    const bool ok = wire.frame(streamed, panel);
    assert(ok && wire.windows == lcd.windows && wire.bytes == lcd.bytes);
    assert(wire.pixels == lcd.pixels);
#endif
    if (check) {
      reference(panel, expected);
      assert(lcd.pixels == expected);
    }
  }
};

void regression() {
  Test t;
  t.draw();
  assert(t.lcd.bytes == int(sizeof(Screen)));
  unsigned colour = 0;
  while (colour < 65536) {
    for (auto &c : t.panel.pixels) c = uint16_t(colour++);
    t.draw();
  }
  std::mt19937 random(0x565);
  for (int count : {1, 2, 17, 100, 800, 19200}) {
    for (int frame = 0; frame < 32; ++frame) {
      for (int j = 0; j < count; ++j)
        t.panel.pixels[count == 19200 ? j : random()%19200] = uint16_t(random());
      t.draw();
    }
  }

  // Simulate missed writes with no further changes to the logical image.
  t.corrupt();
  for (int i = 0; i < 30; ++i) {
    t.draw(false);
    assert(t.lcd.bytes < int(sizeof(Screen)));
  }
  assert(t.lcd.pixels == t.expected);
  t.corrupt();
  t.raster.invalidate();
#ifndef RASTER_NATIVE_ONLY
  t.streamed.invalidate();
#endif
  t.draw();
  assert(t.lcd.bytes == int(sizeof(Screen)));

#ifndef RASTER_NATIVE_ONLY
  // Even the final strip may be lost after all signatures have been cached.
  // An unchanged next frame must immediately restore the entire display.
  for (int failAfter : {0, 3, -1}) {
    for (auto &p : t.panel.pixels) p ^= 0xffff;
    reference(t.panel, t.expected);
    t.wire.failAfter = failAfter;
    t.wire.failFinish = failAfter < 0;
    const bool failed = !t.wire.frame(t.streamed, t.panel);
    assert(failed && t.wire.pixels != t.expected);
    t.wire.failAfter = -1;
    t.wire.failFinish = false;
    const bool repaired = t.wire.frame(t.streamed, t.panel);
    assert(repaired && t.wire.bytes == int(sizeof(Screen)) && t.wire.pixels == t.expected);
  }
#endif
}

struct Local { int hour, minute, second, day_of_month, month, day_of_week; };
Local local(time_t z) {
  const auto t = *localtime(&z);
  return {t.tm_hour, t.tm_min, t.tm_sec, t.tm_mday, t.tm_mon+1, t.tm_wday+1};
}

void weather(time_t start, std::string_view condition, int stepMs) {
  Test t;
  pixel::Scene scene;
  auto &d = scene.data;
  d.online = true;
  d.visitors = false;
  d.temp = 4;
  d.lat = 51;
  d.lon = 10;
  d.wind = 21.2f;
  d.windDir = 233;
  d.cover = condition == "sunny" ? 0 : 99;
  d.condition = condition;

  // Count RGB565 payload and stripWindow calls, excluding the initial
  // full refresh. These are bus-load measurements, not timings on the ESP.
  std::vector<int> bytes;
  int windows = 0;
  for (int ms = 0; ms <= 20000; ms += stepMs) {
    const auto state = scene.render(t.panel, ms, start + ms/1000, ms%1000, local);
    assert(std::string_view(state) == "Clock");
    t.draw();
    if (ms == 0) continue;
    bytes.push_back(t.lcd.bytes);
    windows += t.lcd.windows;
  }
  std::sort(bytes.begin(), bytes.end());
  const double n = bytes.size();
  const double mean = std::accumulate(bytes.begin(), bytes.end(), 0.0)/n;
  std::printf("%-15s %2d ms  %5.1f windows/frame  %7.0f B/frame  p95 %6d  max %6d\n",
              condition.data(), stepMs, windows/n, mean,
              bytes[(bytes.size()*95-1)/100], bytes.back());
}
}  // namespace

int main() {
  regression();
  setenv("TZ", "Europe/Prague", 1);
  tzset();
  tm t{};
  t.tm_year = 126;
  t.tm_mon = 11;
  t.tm_mday = 31;
  t.tm_hour = 11;
  t.tm_min = 17;
  t.tm_sec = 12;
  t.tm_isdst = -1;
  const auto start = mktime(&t);
  for (auto condition : {"rainy", "cloudy", "sunny", "snowy", "lightning-rainy"})
    weather(start, condition, 50);
  weather(start, "rainy", 93);
  puts("PASS: RGB565 facets, random updates, sweep, invalidation and weather frames");
}
