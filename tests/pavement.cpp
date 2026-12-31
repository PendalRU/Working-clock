#include "CityLife.hpp"
#include <cassert>
#include <cstdio>
#include <cstring>

using namespace crew;

namespace {
void seconds(){
  static_assert(cityTop==37 && floorY==61 && digitTop==10);
  auto clock=[](int64_t sec){return Clock{18,22,int(sec%60),7,8,2};};
  for(float alt:{-30.f,0.f,48.f})for(bool rain:{false,true}){
    View v;
    v.rainGear=rain;
    Canvas plain;
    v.showSeconds=false;
    plain.pavement(v,alt);
    for(int s=0;s<60;++s)for(int ms:{0,100,250,450,500,700,999}){
      realTime(v,86400+s,ms,true,clock);
      v.townMs=1234567+s*1000u+ms;
      assert(v.secondMs==ms);
      Canvas c;
      v.showSeconds=false;
      c.pavement(v,alt);
      assert(!memcmp(c.pixels,plain.pixels,sizeof(c.pixels)));
      v.showSeconds=true;
      c.pavement(v,alt);
      const Ink leadingRed=c.pixels[63*64+2+s]>>16;
      assert(leadingRed>200);
      for(int x=0;x<64;++x){
        int cap=62*64+x,edge=cap+64;
        assert(c.pixels[cap] && c.pixels[edge]);
        if(x<2 || x>61){
          assert(c.pixels[cap]==plain.pixels[cap] && c.pixels[edge]==plain.pixels[edge]);
        }
        // Exactly one warm leading marker even in rain and at rollover.
        if(x!=2+s)assert((c.pixels[edge]>>16)<leadingRed);
      }
    }
    realTime(v,86400,0,false,clock);
    assert(v.secondMs>=500);
    Canvas still;
    still.pavement(v,alt);
    assert(still.pixels[62*64+40]==plain.pixels[62*64+40]);
  }
  View v;
  demo(v,turn+1600+77);
  assert(!v.live.second && v.secondMs==77);
}
void orbit(){
  // Check the actual clocks around winter and summer solstices, one lunar
  // cycle at each. Compare the foreground to the same face without the sky.
  for(int64_t start:{int64_t(1780272000),int64_t(1796083200)}){
    int dayPeaks=0,nightPeaks=0;
    for(int day=0;day<30;++day){
      bool sun=false,moon=false;
      for(int m=0;m<1440;m+=4){
        int64_t utc=start+day*86400+m*60;
        auto h=Horizon::at(utc,52,13);
        assert(h.valid);
        int a=Horizon::row(h.sun),b=Horizon::row(h.moon);
        assert(a>=23 && b>=23 && a<=51 && b<=51);
        sun|=a==23;
        moon|=b==23;
      }
      dayPeaks+=sun;
      nightPeaks+=moon;
    }
    assert(dayPeaks==30 && nightPeaks>=27);
  }
  assert(Horizon::row({0,90,35})==51);
  assert(Horizon::row({35,180,35})==23);
  View v;
  v.live=v.before=v.after={8,38,12,24,12,4};
  v.outsideTemp=6;
  for(bool sun:{true,false})for(int a=0;a<=120;++a){
    Horizon h;
    h.valid=true;
    (sun?h.sun:h.moon)=Horizon::Body{a/3.f,60.f+a,40.f};
    v.horizon=h;
    Canvas c;
    c.draw(v);
    Canvas mask=c;
    city::Frame{}.skyBackdrop(c,h,nullptr,Weather::Clear,.48f);
    for(int i=0;i<4096;++i)
      if(mask.pixels[i] || i<20*64 || i>=62*64)assert(c.pixels[i]==mask.pixels[i]);
    if(a==120){
      int center=offY[scene::G]*64+Horizon::column(180);
      assert(!mask.pixels[center] && c.pixels[center]);
    }
  }
}
}
int main(){
  seconds();
  orbit();
  puts("60 kerb lights, rollover and switches, both orbital peaks, foreground preserved");
}
