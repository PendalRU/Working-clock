#include "Scene.hpp"
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <string_view>

namespace {
struct Local { int hour, minute, second, day_of_month, month, day_of_week; };
Local local(time_t z) {
  const auto t = *gmtime(&z);
  return {t.tm_hour, t.tm_min, t.tm_sec, t.tm_mday, t.tm_mon+1, t.tm_wday+1};
}

struct Comparison {
  pixel::Scene scene;
  pixel::Panel retained, pair[2];
  uint32_t now = 0, frames = 0, seed = 0x565;
  static constexpr time_t epoch = 1798715832;

  std::string_view frame() {
    auto &dst = pair[frames & 1];
    auto &last = pair[(frames & 1) ^ 1];
    dst.style = last.style;
    dst.opacity = last.opacity;
    for (auto &p : dst.pixels) {
      seed = seed*1664525u + 1013904223u;
      p = uint16_t(seed >> 16);
    }

    // Both runs start from the same clock state. Identical timestamps keep
    // the shared cloud and wind simulation stationary between the two draws.
    auto alternate = scene;
    const auto at = epoch + now/1000;
    const std::string_view label = scene.render(retained, now, at, now%1000, local);
    const auto second = alternate.render(dst, now, at, now%1000, local);
    assert(label == second);
    for (int i = 0; i < 160*120; ++i) {
      if (retained.pixels[i] != dst.pixels[i]) {
        std::fprintf(stderr, "%s at %u ms, (%d,%d) expected %04x got %04x\n",
                     second, now, i%160, i/160, retained.pixels[i], dst.pixels[i]);
        std::abort();
      }
    }
    ++frames;
    now += 50;
    return label;
  }

  void run(int ms, std::string_view first) {
    const auto label = frame();
    assert(label == first);
    for (int age = 50; age < ms; age += 50) frame();
  }
};
}  // namespace

int main() {
  Comparison c;
  auto &s = c.scene;
  auto &d = s.data;
  d.online = true;
  d.lat = 51; d.lon = 10; d.temp = 4;
  d.wind = 21.2f; d.windDir = 233;
  for (auto condition : {"sunny", "rainy", "cloudy", "snowy", "lightning-rainy"}) {
    d.condition = condition;
    d.cover = d.condition == "sunny" ? 0 : 99;
    c.run(15000, "Clock");
  }
  s.cues.receiveFlight(c.now, "DUBLIN", "PARIS", 120, 4);
  c.run(14000, "Flyover");
  s.preview = true;
  s.previewAt = c.now;
  c.run(29000, "Preview");
  for (int i = 1; i <= 21; ++i) {
    s.cues.choose(i, c.now);
    c.run(pixel::Schedule::lengths[i]*1000, i == 21 ? "Tap check" : "Scene preview");
  }
  for (int i = 1; i <= 13; ++i) {
    if (i == 12) pixel::co2.set(812, c.now);
    s.testCity(i, c.now);
    if (i == 12) {
      c.run(d.duration*1000, "Weather");
      c.run(6000, "Air Check");
    } else c.run(12000, i == 11 ? "Next alarm" : "City preview");
  }
  for (int i = 1; i <= pixel::Controls::giantsPreview; ++i) {
    s.testEvent(i, c.now);
    c.run(27000, "Event preview");
  }
  pixel::rh.set(46, c.now);
  pixel::temperature.set(22.5f, c.now);
  pixel::co2.set(812, c.now);
  for (int i = 1; i <= crew::Doorbell; ++i) {
    s.alert(i, c.now);
    c.run(s.alertSeconds*1000, crew::Notices::label(i));
  }
  uint32_t last = 0;
  pixel::alarm.tick(c.now, true, true, 10, 1, 420, 420, 0, 0, last);
  c.run(3000, "Alarm");
  pixel::alarm.touch(c.now, false, true);
  c.run(6000, "Snoozed");
  c.run(1000, "Clock");
  std::printf("PASS: %u exact alternating framebuffer comparisons, clock, previews, alerts and alarm\n",
              c.frames);
}
