#include "Panorama.hpp"
#include <cassert>
#include <cstdio>
#include <cstring>
using namespace pixel;
static Panel p,q;
static uint32_t top[128*8];
static void draw(Panel &dst,unsigned ms,float cover,bool night,bool clouds=true,bool storm=false){
  cityscape(dst,ms,night?-20:45,180,night?45:-30,180,.5f,clouds,23,180,cover,6,45,45,
            0,storm,{top,16,128,8});
}
static int delta(int y0,int y1){
  int n=0;
  for(int y=y0;y<y1;++y)for(int x=0;x<160;++x)n+=p.at(x,y)!=q.at(x,y);
  return n;
}
static void sky(){
  for(bool night:{false,true}){
    p.style.celestial=q.style.celestial=true;
    draw(p,0,0,night);
    draw(q,0,100,night,false,true);
    assert(!delta(0,120));
    draw(q,0,100,night);
    assert(delta(0,78)>160*74);
    assert(p.at(80,46)!=q.at(80,46));
    if(!night){
      int blue=0;
      for(int y=0;y<78;++y)for(int x=0;x<160;++x){
        auto c=q.at(x,y);
        blue+=int(c&255)-int(c>>16)>50;
      }
      assert(blue<100);
    }
    // At full cloud cover the Sun and full Moon still show through.
    p.style.celestial=false;
    draw(p,0,100,night);
    assert(delta(37,56)>100);
    // The daylight halo extends 33 pixels above the disc at y=46.
    assert(!delta(0,13));
    uint32_t header[128*8];
    std::memcpy(header,top,sizeof(top));
    for(unsigned t=100;t<=5000;t+=100)draw(q,t,100,night);
    assert(delta(0,35)>500&&std::memcmp(top,header,sizeof(top)));
    p.style.celestial=true;
    draw(p,0,100,night,true,true);
    draw(q,0,100,night,true,true);
    assert(!delta(0,120));
  }
}
static void storm(){
  cloud::Thunder fx;
  panorama::Air wind;
  unsigned lit=0,down=0,quiet=0,bankMask=0,hitMask=0;
  for(uint32_t t=0;t<600000;t+=80){
    wind.advance(t,26,270,1);
    std::memset(p.pixels,0,sizeof(p.pixels));
    fx.render(p,t,wind.offset,panorama::halo<Panel>);
    int peak=0;
    for(int y=0;y<116;++y)for(int x=0;x<160;++x)if(p.at(x,y))peak=y;
    if(!peak){quiet++;continue;}
    bankMask|=1u<<fx.bank;
    if(peak==115){down++;hitMask|=1u<<fx.bank;}
    else ++lit;
  }
  assert(quiet>lit&&lit>4*down&&down>150);
  assert(bankMask==4095&&hitMask==4095);
  for(auto t:{0xfffffff0u,0xffffffffu,0u,37u,1550u})draw(p,t,100,true,true,true);
  std::printf("PASS: overcast, discs, wind, 12 storm cells, %u quiet / %u glow / %u ground frames\n",
              quiet,lit,down);
}
int main(){sky();storm();}
