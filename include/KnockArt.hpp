#pragma once
#include "Knock.hpp"
#include "AirReport.hpp"

namespace crew::knock_art {
constexpr Ink cyan=0x44d9ff, green=0x5eff9e, amber=0xffce46;
// Fixed scale with extra resolution at the light end. A strong knock
// cannot shrink all the earlier bars or move the threshold.
inline int height(float mg) {return int(lroundf(32.f*mg/(mg+7.f)));}

inline void reading(Canvas &c,int center,float mg,Ink color) {
  const bool decimal=mg<99.95f;
  const int value=int(lroundf(decimal?mg*10:mg));
  const int whole=decimal?value/10:value;
  const int places=whole>=1000?4:whole>=100?3:whole>=10?2:1;
  int x=center-(6*places+(decimal?9:0))/2;
  air_art::number(c,whole,x,55,places,color);
  if(decimal) {
    x+=places*6;
    c.box(x,60,2,2,color);
    air_art::glyph(c,x+3,55,value%10,color);
  }
}

inline void draw(Canvas &c,const Knock &sensor,uint32_t now) {
  for(auto &pixel:c.pixels)pixel=0;
  const auto &s=sensor.scope;
  notice_art::Scene art{c,now};
  if(!sensor.ready || !(s.limit>0)) {
    art.title("SENSOR",cyan,19);
    art.title(now-s.started<3000?"WAIT":"CHECK",amber,36);
    return;
  }
  const char *title=s.pattern==2?"DOUBLE":s.pattern==1?"SINGLE":"TAP TEST";
  art.title(title,s.pattern?green:0xc2eaff,1);
  constexpr int zero=42;
  const int line=zero-height(s.limit);
  for(int x=0;x<64;++x) {
    for(int y=10;y<zero;y+=8)if(x%4==0)c.dot(x,y,0x34506b);
    const float mg=s.value(x);
    const bool above=mg>=s.limit;
    int top=zero-height(mg);
    // Keep an above-threshold peak visible even at the rounding boundary.
    if(above && top>=line)top=line-1;
    if(!above && top<=line)top=line+1;
    if(top<zero) {
      const Ink color=above?green:cyan;
      for(int y=top;y<zero;++y)c.dot(x,y,y==top?color:shade(color,150-(y-top)*3));
    }
    if(x%4!=3)c.dot(x,line,amber);
    c.dot(x,zero,x%10==3?0x83aacc:0x264967);
  }
  const float peak=s.peak();
  const Ink peakColor=peak>=s.limit?green:cyan;
  art.word("PEAK",4,45,peakColor);
  art.word("LIMIT",34,45,amber);
  c.box(31,45,1,17,0x1d3d57);
  reading(c,16,peak,peakColor);
  reading(c,48,s.limit,amber);
}
}  // namespace crew::knock_art
