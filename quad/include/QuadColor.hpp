#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace quad {
struct ColorOutput {
  static constexpr int solidEnd=5, smoothStart=12; // tenths of a percent
  int tenths=0;
  uint8_t driver=0;
  uint16_t light[256]{};

  // Daylight only. A shared threshold preserves neutral greys. The night
  // LUT contains whole steps so the rank cannot turn on isolated LEDs.
  static constexpr uint8_t rank[64]={
    42,54,19,15,30, 3,38,62,
    11,32, 6,45,63,20,55,29,
    21,56,25,48,33,13,40, 0,
    53,43, 8,18, 1,24,58,35,
    27, 7,34,59,47,51,23,12,
    61,16,49,28,14,36, 2,41,
    37,10,44, 5,17,57,31,50,
     4,26,60,39,52,46, 9,22
  };

  void set(float percent) {
    const int value=std::isfinite(percent)?int(std::clamp(percent,.1f,100.f)*10+.5f):1;
    if(value==tenths)return;
    tenths=value;
    // Target white in enabled pixel clocks per 11 x 256 transfer cycle.
    // Keep fine control at bedside levels. Taper high settings so the
    // brightest setting fits 15 ticks per LSB with margin around LAT.
    const float ticks=value<10 ? 3.f+2.516f*value :
      value<=450 ? value*2.816f : 1267.2f+(value-450)*(637.8f/550.f);
    driver=std::clamp(int(ceilf(ticks/127.f)),1,15);
    const float peak=std::min(ticks/driver,127.f)*64.f;
    // At 0.1% white is just 5.516 OE ticks. A single tick on a dark
    // background is very visible. Quantize flat colours uniformly through
    // 0.5%, then interpolate toward the regular curve at 1.2%. Both
    // endpoints use driver 1. No frame-dependent brightness changes.
    constexpr float solidTicks=3.f+2.516f*solidEnd;
    constexpr float smoothTicks=2.816f*smoothStart;
    auto solid=[](float linear,float ticks){
      return 64*std::min(int(ticks),int(linear*ticks+.5f));
    };
    for(int c=0;c<256;c++) {
      const float s=c/255.f;
      const float linear=s<=.04045f?s/12.92f:powf((s+.055f)/1.055f,2.4f);
      if(value<=solidEnd)light[c]=solid(linear,ticks);
      else if(value<smoothStart){
        const int from=solid(linear,solidTicks);
        const int to=int(linear*smoothTicks*64.f+.5f);
        constexpr int span=smoothStart-solidEnd;
        light[c]=from+((to-from)*(value-solidEnd)+span/2)/span;
      }else light[c]=uint16_t(linear*peak+.5f);
    }
  }
  float darkSky() const {
    return std::clamp(float(smoothStart-tenths)/(smoothStart-solidEnd),0.f,1.f);
  }
  uint32_t apply(uint32_t rgb,int x,int y) const {
    if(!rgb)return 0;
    const int threshold=63-rank[(y&7)*8+(x&7)];
    auto code=[&](uint8_t channel)->uint32_t{
      const int q=(light[channel]+threshold)>>6;
      // Exact inverse of the driver's floor(code * 127 / 255).
      return q ? 2*q+1 : 0;
    };
    return code(rgb>>16)<<16 | code(rgb>>8)<<8 | code(rgb);
  }
};
}
