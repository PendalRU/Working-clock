#include "Dance.hpp"
#include "Clouds.hpp"
#include <cassert>
#include <cstdio>

using namespace crew;

static int changes(const Canvas& a,const Canvas& b, float percent=3.8f) {
  Level level=brightness(percent);
  int n=0;
  for(int i=0;i<4096;i++)
    if(level.apply(a.pixels[i])!=level.apply(b.pixels[i]))++n;
  return n;
}
int main() {
  View v;
  v.before=v.live=v.after=Clock{18,58,25,28,12,1};
  Canvas base;
  base.draw(v);
  int dimChanges=4096,fullChanges=4096,nightMinimum=4096;
  Level night=brightness(.1f);
  assert(party::illuminate(0x489c68,0x765adc,0)==0x489c68);
  assert(party::illuminate(0xffffff,0x765adc,1)==0xffffff);
  sky::CloudBank clouds;
  int mixed=0;
  DanceStage dance;
  for(unsigned n=0;n<240;n++) {
    unsigned ms=n*733;
    Canvas quiet=base,hit=base,next=base;
    party::lights(quiet,ms,0,1,n);
    party::lights(hit,ms,1,1,n);
    party::lights(next,ms,1,1,n+1);
    // Every projector retains a visible core on the dimmest CIE curve.
    int pilots=changes(quiet,base,.1f);
    if(pilots<nightMinimum)nightMinimum=pilots;
    for(int x:{3,14,30,49,60}){
      int lit=0, y=floorY-skylineHeights[x/4];
      for(int dy=0;dy<7;++dy)for(int dx=-1;dx<=1;++dx){
        int i=64*(y-dy)+x+dx;
        if(!base.pixels[i] && night.apply(quiet.pixels[i]))++lit;
      }
      assert(lit>=5);
    }
    // A hue change at the bottom of the beat must not flash the whole sky.
    Canvas rest=base;
    party::lights(rest,ms,0,1,n+1);
    assert(changes(rest,quiet)==0);
    int dim=changes(quiet,hit,.1f),full=changes(quiet,hit);
    if(dim<dimChanges)dimChanges=dim;
    if(full<fullChanges)fullChanges=full;
    assert(dim>40 && full>110 && changes(hit,next,.1f)>40);
    Weather condition=Weather(n%8);
    clouds.advance(ms,30,85,100,true);
    auto backdrop=[&](Canvas& c){
      drawWeather(c,condition,ms);
      clouds.draw(c,condition);
    };
    Canvas sky=base,mix=base;
    backdrop(sky);
    party::lights(mix,ms,.85f,0,n,backdrop);
    assert(changes(mix,sky)==0);
    mix=base;
    party::lights(mix,ms,.85f,1,n,backdrop);
    Canvas dancing;
    dance.draw(dancing,v,ms,true,backdrop);
    for(int y=0;y<64;y++)for(int x=0;x<64;x++){
      int i=64*y+x;
      if(!base.pixels[i] && sky.pixels[i] && mix.pixels[i]!=sky.pixels[i])++mixed;
      for(int shift:{0,8,16}){
        unsigned under=(sky.pixels[i]>>shift)&255;
        assert(((mix.pixels[i]>>shift)&255)>=under);
        if(y<cityTop)assert(((dancing.pixels[i]>>shift)&255)>=under);
      }
      if(y<11 || y>floorY || (y<cityTop && base.pixels[i])) {
        assert(mix.pixels[i]==base.pixels[i] && dancing.pixels[i]==base.pixels[i]);
        assert(hit.pixels[i]==base.pixels[i]);
        assert(quiet.pixels[i]==base.pixels[i]);
      }
    }
    for(int who=0;who<4;who++)for(int center:{6,22,41,57}){
      Canvas still=base,tap=base,kick=base;
      party::dancer(still,center,who,0,n);
      party::dancer(tap,center,who,0,n+1);
      party::dancer(kick,center,who,1,n);
      assert(changes(still,tap)==0 && changes(still,kick,.1f)>35);
      int helmet=0,gloves=0;
      for(int y=cityTop;y<=floorY;y++)for(int x=center-6;x<=center+6;x++){
        auto pixel=kick.pixels[y*64+x];
        if(pixel==0xffeb7a)helmet++;
        if(pixel==0xfff1d6)gloves++;
      }
      assert(helmet==4 && gloves==2);
    }
  }
  assert(mixed>1000);
  printf("Pilot lights retain at least %d pixels at 0.1%%, %d weather overlaps verified\n",nightMinimum,mixed);
  printf("Beat graphics across 240 hits. Minimum changed lights %d at 0.1%% and %d at 3.8%%. Eight-count routine and neutral pose OK\n",dimChanges,fullChanges);
}
