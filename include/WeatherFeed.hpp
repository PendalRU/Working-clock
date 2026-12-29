#pragma once
#include <string_view>
#include "Weather.hpp"

namespace crew {
// HA's current weather condition. Never infer precipitation from humidity,
// cloud cover, or a forecast for the next hour.
inline Weather fromCondition(std::string_view value) {
  if (value == "rainy") return Weather::Rain;
  if (value == "pouring") return Weather::Downpour;
  if (value == "snowy") return Weather::Snow;
  if (value == "snowy-rainy") return Weather::Sleet;
  if (value == "lightning-rainy") return Weather::Lightning;
  if (value == "lightning") return Weather::DryStorm;
  if (value == "fog") return Weather::Fog;
  return Weather::Clear;
}

struct WeatherFeed {
  Weather current = Weather::Clear;
  uint32_t started = 0;
  static constexpr uint32_t previewMs = 30000;
  void receive(std::string_view value) { current = fromCondition(value); }
  // Indices follow the City weather selector. Only persistent modes are
  // written to NVS. A preview never changes the preferred combination.
  enum : size_t { Auto, Off, Clouds, Precipitation, TestRain, TestSnow };
  static bool preview(size_t i) { return i==TestRain || i==TestSnow; }
  static size_t normal(size_t i) { return i<TestRain ? i : size_t(Auto); }
  size_t mode(size_t selection, size_t preferred, uint32_t ms) const {
    if (selection < TestRain || (preview(selection) && ms-started<previewMs))
      return selection;
    return normal(preferred);
  }
  static bool clouds(size_t selection, bool connected) {
    return preview(selection) || (connected && (selection==Auto || selection==Clouds));
  }
  Weather condition(size_t selection, bool connected) {
    if (!connected) current = Weather::Clear;
    switch (selection) {
      case Auto: return current;
      case Precipitation:
        if (current==Weather::DryStorm || current==Weather::Fog) return Weather::Clear;
        return current==Weather::Lightning ? Weather::Rain : current;
      case TestRain: return Weather::Rain;
      case TestSnow: return Weather::Snow;
      default: return Weather::Clear;
    }
  }
};
inline WeatherFeed weatherFeed;
} // namespace crew
