#pragma once
#include <stdint.h>
#include <algorithm>
#include <cmath>

namespace pixel {
// A side-on city has two directions. Use the full measured wind speed
// for each pair of compass points, in km/h with right positive.
inline float cityWind(float kmh,float bearing){
  if(!(kmh>0 && std::isfinite(kmh) && bearing>=0 && bearing<=360))return 0;
  const float speed=std::min(kmh,80.f);
  return bearing>=45 && bearing<225 ? speed : -speed; // E/S right, W/N left
}

struct Style {
  uint32_t hours=0xa7dff8,minutes=0xffbe56;
  bool lively=true,city=true,celestial=true,season=true,lights=true,lamps=true;
  bool rain=false,night=false;
  float wind=0,windDir=NAN;
};
struct Panel {
  uint16_t pixels[160*120]{};
  Style style{};
  float opacity=1.f; // Shared only by the clock glyphs during a cinematic fade.
  static constexpr uint16_t pack(uint32_t c) {
    return uint16_t((c>>8 & 0xf800) | (c>>5 & 0x7e0) | (c>>3 & 31));
  }
  static constexpr uint32_t expand(uint16_t c) {
    const uint32_t f=((c&0xf800u)<<8)|((c&0x7e0u)<<5)|((c&31u)<<3);
    return f|((f>>5)&0x070007)|((f>>6)&0x000300);
  }
  uint32_t at(int x,int y) const {return unsigned(x)<160 && unsigned(y)<120 ? expand(pixels[y*160+x]):0;}
  void dot(int x,int y,uint32_t c){
    if(unsigned(x)<160 && unsigned(y)<120)
      pixels[y*160+x]=pack(opacity>=1.f?c:blend(at(x,y),c,opacity));
  }
  void box(int x,int y,int w,int h,uint32_t c){
    int a=std::max(0,x), b=std::min(160,x+w);
    if(b>a)for(int j=std::max(0,y);j<std::min(120,y+h);++j){
      if(opacity>=1.f)std::fill(pixels+j*160+a,pixels+j*160+b,pack(c));
      else if(opacity>0)for(int i=a;i<b;i++)dot(i,j,c);
    }
  }
  static uint32_t blend(uint32_t a,uint32_t b,float f){
    if(f<=0)return a;
    if(f>=1)return b;
    unsigned t=unsigned(256*f);
    return (((a&0xff00ff)*(256-t)+(b&0xff00ff)*t)>>8&0xff00ff) |
        (((a&0xff00)*(256-t)+(b&0xff00)*t)>>8&0xff00);
  }
  void tint(int x,int y,uint32_t c,float f){dot(x,y,blend(at(x,y),c,f));}
};
}
