#pragma once
#include "Crew64.hpp"

namespace crew {
enum class Weather : uint8_t { Clear, Rain, Downpour, Snow, Sleet, Lightning, Fog, DryStorm };

namespace sky {
inline int wrap(int x) { return int(unsigned(x) & 63u); }
inline int roof(int x) { return floorY + 1 - skylineHeights[wrap(x) / 4]; }

// Weather sits behind all existing art. Keep a quiet margin around the date,
// a dimmer sky behind the time and the brightest drops near the rooftops.
inline void put(Canvas& c, int x, int y, Ink color) {
  if(y < 11 || y >= floorY) return;
  auto& pixel = c.pixels[64*y + wrap(x)];
  if(pixel) return;
  constexpr int ramp=cityTop-5;
  int light = y < 15 ? (y-10)*32 : y < ramp ? 128 : y < ramp+8 ? 128+(y-ramp)*16 : 256;
  pixel = shade(color, light);
}

// These oscillators and the falling particles use unsigned fixed-point phase.
// They work at any frame rate, including missed frames and millis() rollover.
inline int drift(uint32_t phase, int amplitude) {
  return ((abs(int(phase & 65535u) - 32768) * amplitude + 8192) >> 14) - amplitude;
}

// A second, closer layer starts just above the skyline. Keep its speed
// comparable to the longer paths behind the digits and give each pass new x.
inline constexpr int nearStart=cityTop-4;
inline int fall(uint32_t phase, bool close) {
  int start=close?nearStart:10;
  return start + int(((phase & 65535u) * (floorY+3-start)) >> 16);
}
inline int laneAt(uint32_t phase, uint32_t seed) {
  uint32_t key = (phase >> 16) ^ seed;
  return int(((key ^ (key >> 16))*2246822519u) >> 26);
}
inline void rain(Canvas& c, uint32_t ms, unsigned count, bool heavy) {
  for(unsigned i=0; i<count; ++i) {
    uint32_t seed = i*2654435761u + 0x61758fabu;
    bool close = i%4 == 2;
    uint32_t phase = seed + ms * (close ? 2u : 1u) * (38u + (seed >> 28) + (heavy ? 7u : 0u));
    int y = fall(phase, close);
    // Each pass begins on a new lane. The entire tapered trail follows one
    // sloped line, so the tail passes through the previous head's position.
    int lane = laneAt(phase, seed);
    int x = lane - y/4;
    int top = roof(x);
    if(y >= top && y < top+2 && (i & 1u)) {
      put(c,x-1,top-2,0x34678a);
      put(c,x+1,top-2,0x34678a);
    }
    int length = heavy ? 4 : 3;
    Ink head = i % 3 ? 0x4ca3e0 : 0x76bded;
    for(int k=0; k<length && (!close || y-k>=nearStart); ++k)
      put(c,lane-(y-k)/4,y-k,shade(head,256-k*(heavy ? 64 : 90)));
  }
}

inline void snow(Canvas& c, uint32_t ms, unsigned count, bool settled) {
  if(settled) {
    // Broken caps leave lit windows and the antennae visible.
    for(int b=0;b<16;++b) {
      int x=b*4, y=roof(x)-1;
      put(c,x+1,y,0x679eb1);
      put(c,x+2,y,0x82b9ce);
      if(b%3) put(c,x+((b&1)?3:0),y,0x477089);
    }
  }
  int wind = drift(ms*5u, 3);
  for(unsigned i=0; i<count; ++i) {
    uint32_t seed = i*2246822519u + 0x279851bdu;
    bool close = i%4 == 2;
    uint32_t phase = seed + ms * (close ? 2u : 1u) * (6u + (seed >> 29));
    int y = fall(phase, close);
    int lane = laneAt(phase, seed);
    int x = lane + wind + drift(seed + ms*(12u+i%9u),2) - y/18;
    if(y >= roof(x)) continue;
    put(c,x,y,i%3 ? 0xa2c8e3 : 0xd8eff9);
    if(i%8 == 3) for(int s:{-1,1}) {
      put(c,x+s,y,0x47657e);
      put(c,x,y+s,0x47657e);
    }
  }
}

inline void fog(Canvas& c, uint32_t ms) {
  // Wisps slide past at different depths and disappear behind tall buildings.
  for(unsigned i=0;i<10;++i) {
    uint32_t seed=i*2654435761u;
    int x=int((seed-ms*(2u+i%3u)) >> 10 & 63u);
    int y=cityTop+1+(i*3)%10, radius=4+int(i%4);
    for(int k=-radius;k<=radius;++k)
      put(c,x+k,y,shade(0x7794ad,170-abs(k)*20));
  }
}

inline void storm(Canvas& c, uint32_t ms) {
  // A small storm cloud and a steady amber bolt, without screen flashes.
  int x=13+drift(ms*4u,1);
  for(int j=0;j<3;++j) {
    int radius = 2+j*2;
    for(int k=-radius;k<=radius;++k)
      put(c,x+k,cityTop+1+j,j==0 ? 0x749bc6 : j==1 ? 0x5577a2 : 0x334671);
  }
  for(int k=0;k<6;++k) put(c,x+1-k%3,cityTop+4+k/3*2+(k%3),0xffb244);
  put(c,x,cityTop+6,0xffd073);
}
} // namespace sky

inline void drawWeather(Canvas& canvas, Weather condition, uint32_t nowMs) {
  switch(condition) {
    case Weather::Clear: return;
    case Weather::Rain: sky::rain(canvas,nowMs,32,false); break;
    case Weather::Downpour: sky::rain(canvas,nowMs,49,true); break;
    case Weather::Snow: sky::snow(canvas,nowMs,46,true); break;
    case Weather::Sleet:
      sky::snow(canvas,nowMs,23,false);
      sky::rain(canvas,nowMs,19,false);
      break;
    case Weather::Lightning:
      sky::storm(canvas,nowMs);
      sky::rain(canvas,nowMs,34,false);
      break;
    case Weather::Fog: sky::fog(canvas,nowMs); break;
    case Weather::DryStorm: sky::storm(canvas,nowMs); break;
  }
}
} // namespace crew
