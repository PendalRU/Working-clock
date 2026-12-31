#include "Weather.hpp"
#include <cassert>
#include <cstdio>
#include <cstring>
using namespace crew;

static int checkFrame(const Canvas& base, Weather mode, uint32_t ms) {
  Canvas frame=base;
  drawWeather(frame,mode,ms);
  int changed=0;
  for(int i=0;i<4096;++i) {
    if(frame.pixels[i]==base.pixels[i]) continue;
    // Not even a single window, worker, ladder, digit, Moon or progress LED
    // may be overwritten by the sky. A missed frame must not change this.
    assert(!base.pixels[i] && i/64>=11 && i/64<floorY);
    ++changed;
  }
  assert(changed<220);
  Canvas repeat=base;
  drawWeather(repeat,mode,ms);
  assert(!memcmp(frame.pixels,repeat.pixels,sizeof(frame.pixels)));
  return changed;
}

int main() {
  assert(sky::fall(0,true)==cityTop-4 && sky::fall(0,false)==10);
  assert(sky::fall(65535,true)==floorY+2 && sky::fall(65535,false)==floorY+2);
  constexpr Weather modes[]={Weather::Rain,Weather::Downpour,Weather::Snow,
    Weather::Sleet,Weather::Lightning,Weather::Fog,Weather::DryStorm};
  View v;
  v.before=v.live=v.after=Clock{8,8,28,21,2,6};
  v.moon=.65f;
  Canvas steady;
  steady.draw(v);
  for(int x=0;x<64;++x) {
    int y=sky::roof(x);
    assert(steady.pixels[y*64+x]);
    if((x%4)!=1) assert(!steady.pixels[(y-1)*64+x]);
  }
  Canvas first[7];
  int density[7]{};
  for(unsigned i=0;i<7;++i) {
    Weather mode=modes[i];
    first[i]=steady;
    drawWeather(first[i],mode,0);
    for(unsigned other=0;other<i;++other)
      assert(memcmp(first[i].pixels,first[other].pixels,sizeof(first[i].pixels)));
    int movement=0;
    for(uint32_t t=0;t<30000;t+=50) {
      int n=checkFrame(steady,mode,t);
      assert(n>0);
      density[i]+=n;
      Canvas moving=steady;
      drawWeather(moving,mode,t);
      if(memcmp(moving.pixels,first[i].pixels,sizeof(moving.pixels))) ++movement;
    }
    assert(movement>(mode==Weather::DryStorm ? 180 : 570));
    assert(checkFrame(steady,mode,UINT32_MAX)>0);
  }
  assert(density[1]>density[0]*3/2);
  assert(checkFrame(steady,Weather::Clear,0)==0);
  for(int t=0;t<demoLength;t+=50) {
    View live;
    demo(live,t,&v.live);
    live.moon=.65f;
    Canvas frame;
    frame.draw(live);
    for(auto mode:modes) checkFrame(frame,mode,t);
    assert(checkFrame(frame,Weather::Clear,t)==0);
  }
  puts("Seven weather animations, clear sky, uptime wrap and pixel preservation OK");
}
