#pragma once
#include <cmath>
#include <cstdint>
#include <cstdio>
#if __has_include("Forecast.hpp")
#include "Forecast.hpp"
#else
#include "include/Forecast.hpp"
#endif

#ifdef ESP_PLATFORM
#include <atomic>
#include <cstring>
#include "esp_crt_bundle.h"
#include "esp_http_client.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esphome/components/json/json_util.h"
#include "esphome/core/time.h"
#endif

namespace crew {
// Current and hourly data by Open-Meteo (https://open-meteo.com/), CC BY 4.0.
// The original weather codes are grouped into the clock's animation types.
struct OpenMeteo {
  struct Sample {
    int64_t time;
    int code;
    float speed, direction, clouds;
    float celsius=NAN;
  };
  float temperature=NAN;
  struct Hour {int64_t time; int code; float temperature;};
  // Keep the UTC timestamp of each local slot, including across daylight saving.
  template<class Local>
  static bool outlook(const Hour *rows,size_t count,int64_t utc,Local local) {
    char wire[201]="v1|";
    size_t pos=3;
    int kept=0;
    for(size_t i=0;i<count && kept<forecast::Feed::maxSlots;++i) {
      const auto &h=rows[i];
      if(h.time<=utc || h.time>utc+48*3600 || h.time%3600 ||
         !(h.temperature>=-90 && h.temperature<=90) || !map(h.code))continue;
      const auto z=local(h.time);
      if(z.minute || (z.hour!=8 && z.hour!=14 && z.hour!=20))continue;
      const int n=std::snprintf(wire+pos,sizeof(wire)-pos,"%s%d,%s,%d",kept?";":"",
          int(h.time/60),map(h.code),
          int(lroundf(h.temperature*10)));
      if(n<=0 || size_t(n)>=sizeof(wire)-pos)return false;
      pos+=n;
      ++kept;
    }
    return kept && forecast::feed.receive(int(utc/60),{wire,pos},utc);
  }
  float windKmh=0, bearing=0, cover=0;
  static constexpr uint32_t minute=60000, maxAge=45*minute;
  static const char *map(int code) {
    switch (code) {
      case 0: case 1: return "sunny";
      case 2: return "partlycloudy";
      case 3: return "cloudy";
      case 45: case 48: return "fog";
      case 51: case 53: case 55: case 56: case 57:
      case 61: case 63: case 66: case 80: case 81: return "rainy";
      case 65: case 67: case 82: return "pouring";
      case 71: case 73: case 75: case 77: case 85: case 86: return "snowy";
      case 95: case 96: case 97: case 99: return "lightning-rainy";
      default: return nullptr;
    }
  }

  bool fresh(uint32_t now) const { return valid && now-received < lifetime; }
  const char *condition() const { return label; }
  bool accept(const Sample &s,int64_t utc,uint32_t now) {
    if (!map(s.code) || !(s.speed>=0 && s.speed<=500 && s.direction>=0 &&
          s.direction<=360 && s.clouds>=0 && s.clouds<=100) ||
        s.time>utc+300 || s.time<=utc-maxAge/1000) return false;
    lifetime=maxAge-(utc>s.time ? uint32_t(utc-s.time)*1000 : 0);
    measured=s.time;
    received=now;
    temperature=s.celsius;
    windKmh=s.speed; bearing=s.direction; cover=s.clouds; label=map(s.code);
    valid=true;
    return true;
  }

  const char *tick(uint32_t now,int64_t utc,bool enabled,float lat,float lon,
                   bool connected,bool ringing) {
    const bool location=lat>=-90 && lat<=90 && lon>=-180 && lon<=180 && (lat!=0 || lon!=0);
    const bool clock=utc>=1735689600LL && utc<4102444800LL;
    const bool on=enabled && location;
    if (on!=active || (on && (latitude!=lat || longitude!=lon))) {
      active=on; latitude=lat; longitude=lon;
      forecast::feed={};
      changed=now; valid=false; retry=false; edited=true;
      ++generation;
    }
    if (!clock || !fresh(now) || measured>utc+300 || measured<=utc-maxAge/1000)
      valid=false;
#ifdef ESP_PLATFORM
    if (busy && job.done.load(std::memory_order_acquire)) {
      busy=false;
      if (active && generation==job.generation) {
        retry=!(clock && job.ok && accept(job.result,utc,now));
        if(!retry)outlook(job.hours,job.count,utc,esphome::ESPTime::from_epoch_local);
      }
    }
#endif
    if (!enabled) return "Open-Meteo off";
    if (!location) return "Set weather coordinates";
    if (!clock) return "Waiting for time";
    // Let both coordinates settle. Editing or toggling cannot bypass the
    // one-minute floor, even if an earlier download is still in flight.
    const uint32_t cooldown=edited ? minute : (retry ? 5 : 15)*minute;
    if (connected && !ringing && !busy && now-changed>=10000 &&
        (!requested || now-lastRequest>=cooldown)) {
      requested=true; edited=false; lastRequest=now;
#ifdef ESP_PLATFORM
      job.done.store(false,std::memory_order_relaxed);
      job.generation=generation;
      std::snprintf(job.url,sizeof(job.url),
          "https://api.open-meteo.com/v1/forecast?latitude=%.2f&longitude=%.2f"
          "&current=temperature_2m,weather_code,cloud_cover,wind_speed_10m,wind_direction_10m"
          "&hourly=temperature_2m,weather_code&forecast_hours=32"
          "&wind_speed_unit=kmh&timeformat=unixtime",double(lat),double(lon));
      busy=xTaskCreatePinnedToCore(download,"clock-weather",12288,&job,
                                   tskIDLE_PRIORITY+1,nullptr,0)==pdPASS;
      retry=!busy;
#endif
    }
    if (valid) {
      std::snprintf(status,sizeof(status),"Open-Meteo%s / %s / %.0f%% clouds / %.1f km/h / %.0f deg",
                    (retry || !connected)?" (cached)":"",label,double(cover),double(windKmh),double(bearing));
      return status;
    }
    if (!connected) return "Waiting for Wi-Fi";
    if (busy) return "Fetching Open-Meteo";
    if (retry) return "Open-Meteo unavailable, retrying";
    return "Waiting for weather";
  }

 private:
  uint32_t received=0, lifetime=0, changed=0, lastRequest=0, generation=0;
  int64_t measured=0;
  float latitude=0, longitude=0;
  bool active=false, valid=false, requested=false, edited=false, busy=false, retry=false;
  const char *label="clear";
  char status[96]{};
#ifdef ESP_PLATFORM
  // Only the worker touches this job while in flight. No ESPHome entities
  // or render state are accessed on the worker core.
  struct Job {
    std::atomic<bool> done{false};
    uint32_t generation=0;
    char url[320]{};
    char body[4096]{};
    Hour hours[32]{};
    size_t count=0;
    size_t size=0;
    bool ok=false;
    Sample result{};
  } job;

  static esp_err_t collect(esp_http_client_event_t *event) {
    if (event->event_id!=HTTP_EVENT_ON_DATA || event->data_len<=0) return ESP_OK;
    auto &j=*static_cast<Job *>(event->user_data);
    const size_t n=size_t(event->data_len);
    if (n>sizeof(j.body)-j.size) {
      j.size=sizeof(j.body);
      return ESP_FAIL;
    }
    std::memcpy(j.body+j.size,event->data,n);
    j.size+=n;
    return ESP_OK;
  }

  static bool parse(Job &j) {
    if (!j.size || j.size>=sizeof(j.body)) return false;
    JsonDocument doc;
    if (deserializeJson(doc,j.body,j.size,DeserializationOption::NestingLimit(4))) return false;
    const auto c=doc["current"].as<JsonObjectConst>();
    if (!c["time"].is<int64_t>() || !c["weather_code"].is<int>() ||
        !c["cloud_cover"].is<float>() || !c["wind_speed_10m"].is<float>() ||
        !c["wind_direction_10m"].is<float>() || !c["temperature_2m"].is<float>()) return false;
    j.result={c["time"].as<int64_t>(),c["weather_code"].as<int>(),
              c["wind_speed_10m"].as<float>(),c["wind_direction_10m"].as<float>(),
              c["cloud_cover"].as<float>(),c["temperature_2m"].as<float>()};
    if(!(j.result.celsius>=-90 && j.result.celsius<=90))return false;
    const auto h=doc["hourly"].as<JsonObjectConst>();
    const auto times=h["time"].as<JsonArrayConst>();
    const auto codes=h["weather_code"].as<JsonArrayConst>();
    const auto temps=h["temperature_2m"].as<JsonArrayConst>();
    j.count=0;
    for(size_t i=0;i<times.size() && i<32;++i) {
      if(!times[i].is<int64_t>() || !temps[i].is<float>() || !codes[i].is<int>())continue;
      j.hours[j.count++]={times[i].as<int64_t>(),codes[i].as<int>(),temps[i].as<float>()};
    }
    return true;
  }

  static void download(void *arg) {
    auto &j=*static_cast<Job *>(arg);
    j.size=0; j.ok=false;
    esp_http_client_config_t config{};
    config.url=j.url;
    config.timeout_ms=5000;
    config.disable_auto_redirect=true;
    config.crt_bundle_attach=esp_crt_bundle_attach;
    config.event_handler=collect;
    config.user_data=&j;
    config.user_agent="Working-Clock/1.0";
    if (auto client=esp_http_client_init(&config)) {
      const bool complete=esp_http_client_perform(client)==ESP_OK &&
          esp_http_client_get_status_code(client)==200 &&
          esp_http_client_is_complete_data_received(client);
      esp_http_client_cleanup(client);
      j.ok=complete && parse(j);
    }
    j.done.store(true,std::memory_order_release);
    vTaskDelete(nullptr);
  }
#endif
};
inline OpenMeteo meteo;
} // namespace crew
