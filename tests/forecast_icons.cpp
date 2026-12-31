#include "ForecastIcons.hpp"
#include <cassert>
#include <cstdio>
#include <cstring>

using namespace crew;
int main(){
  constexpr Ink untouched=0x102031;
  for(auto condition:{"sunny","clear-night","partlycloudy","cloudy","rainy","pouring",
      "snowy","snowy-rainy","lightning","lightning-rainy","hail","windy","windy-variant",
      "fog","exceptional","","unknown","unavailable"}){
    for(bool large:{false,true})for(bool night:{false,true}){
      int w=large?24:17,h=large?20:14;
      Canvas frame,first;
      bool moving=false;
      for(int ms=0;ms<=6000;ms+=50){
        for(auto& px:frame.pixels)px=untouched;
        (large?forecast::currentIcon:forecast::icon)(frame,9,10,condition,night,ms);
        int lit=0;
        for(int i=0;i<4096;++i)if(frame.pixels[i]!=untouched){
          assert(frame.pixels[i] && frame.pixels[i]<=0xffffff);
          assert(i%64>=9 && i%64<9+w && i/64>=10 && i/64<10+h);
          ++lit;
        }
        assert(lit>=7);
        if(!ms)first=frame;
        else moving|=bool(memcmp(first.pixels,frame.pixels,sizeof(first.pixels)));
      }
      if(*condition && strcmp(condition,"unknown") && strcmp(condition,"unavailable"))assert(moving);
    }
  }
  puts("Forecast icons: 17x14 and 24x20, day, night, static frames, motion and bounds OK");
}
