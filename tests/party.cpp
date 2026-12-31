#include "Dance.hpp"
#include "Weather.hpp"
#include <cassert>
#include <cstring>
#include <cstdio>
using namespace crew;

int different(const Canvas& a,const Canvas& b) {
  int n=0;
  for(int i=0;i<4096;++i)if(a.pixels[i]!=b.pixels[i])++n;
  return n;
}
int main() {
  View v;
  v.before=v.live=v.after=Clock{0,0,15,1,1,5};
  v.moon=.65f;
  Canvas base;
  base.draw(v);
  DanceStage dance;
  Canvas a=base;
  dance.draw(a,v,0,true);
  assert(!different(a,base));
  int peaks=0;
  for(unsigned ms=0;ms<30000;ms+=50) {
    Canvas beat=base;
    dance.draw(beat,v,ms,true);
    if(ms>2000) {
      assert(different(base,beat)>160);
      int hands=0,helmets=0;
      for(int y=cityTop;y<=floorY;++y)for(int x=0;x<64;++x) {
        Ink color=beat.pixels[64*y+x];
        if(color==0xffeb7a)++helmets;
        if(color==0xfff1d6 && y<floorY-8)++hands;
      }
      assert(helmets==16);
      if(hands)++peaks;
    }
    for(int i=0;i<4096;++i) {
      int y=i/64;
      if(y<11 || y>floorY || (y<cityTop && base.pixels[i])) {
        assert(beat.pixels[i]==base.pixels[i]);
      }
    }
  }
  assert(peaks>140);
  Canvas wrap=base;
  dance.draw(wrap,v,UINT32_MAX,true);
  drawFireworks(wrap,UINT32_MAX);
  // Render a full ten-minute celebration with active weather. All existing
  // objects, right down to the antennae and window glints, must survive.
  int visible=0;
  for(unsigned t=0;t<600000;t+=50) {
    Canvas lit=base;
    drawFireworks(lit,t);
    int dots=0;
    for(int i=0;i<4096;++i)if(lit.pixels[i]!=base.pixels[i]) {
      assert(base.pixels[i]==0 && i/64>=11 && i/64<floorY);
      ++dots;
    }
    if(dots>=10)++visible;
    assert(dots<230);
  }
  assert(visible>9500);
  puts("Eight-count choreography, four dancing workers, sky clearance and 12000 firework frames OK");
}
