#include "Clouds.hpp"
#include <cassert>
#include <cstdio>
#include <cstring>
using namespace crew;
using namespace crew::sky;

static void sunset(){
  Canvas c,previous;
  Horizon horizon{{1,248},{-23,43},true};
  CloudBank clouds;
  clouds.cover=100;
  // Reproduce the sunset at 16:23. The first and last samples on a cloud
  // edge must approach the illuminated sky continuously in both directions.
  constexpr Ink amber=0xe85342, blue=0x263e62;
  for(int f=0;f<=256;++f){
    Layer layer(c);
    c.pixels[64*45+35]=amber;
    layer.span(35,45,blue,0,f,256);
    auto p=c.pixels[64*45+35];
    for(int s:{0,8,16}){
      int a=(amber>>s)&255,b=(blue>>s)&255;
      assert(int((p>>s)&255)==(a*(256-f)+b*f+128)/256);
    }
    c.pixels[64*45+35]=0;
  }
  // Sweep through overlapping cloud edges and wrap using tiny increments.
  int changes=0,peak=0;
  for(int base:{0,9,16,30,35,62,128,255})for(int i=-256;i<=256;++i){
    clouds.travel=base+i/256.f;
    if(clouds.travel<0)clouds.travel+=256;
    if(clouds.travel>=256)clouds.travel-=256;
    c=Canvas{};
    c.box(21,41,3,7,0xaac311);
    Layer layer(c);
    horizon.glow(c);
    clouds.draw(layer,Weather::Clear);
    for(int y=41;y<=47;++y)for(int x=0;x<64;++x){
      auto k=y*64+x, p=int(c.pixels[k]);
      if(x>=21&&x<24)assert(p==0xaac311);
      assert(p);
      if(i==-256)continue;
      for(int s:{0,8,16}){
        int jump=abs(((p>>s)&255)-int((previous.pixels[k]>>s)&255));
        if(jump>peak)peak=jump;
        changes+=jump!=0;
      }
    }
    previous=c;
  }
  assert(changes>5000&&peak<=5);
  printf("Sunset edges, overlap and wrap: %d channel changes, largest step %d/255 per 1/256 pixel\n",changes,peak);
}
int main() {
  sunset();
  assert(cloudCover("unknown",84)==0 && cloudCover("unavailable",84)==0);
  assert(cloudCover("partlycloudy",39.1f)==39.1f && cloudCover("cloudy",NAN)>75);
  assert(cloudCover("clear-night",NAN)==0 && cloudCover("rainy",NAN)>60);
  assert(kmh(10,"m/s")==36 && kmh(10,"km/h")==10 && kmh(NAN,"km/h")==0);
  assert(CloudBank::target(0,288)==0 && CloudBank::target(15,90)>0);
  assert(CloudBank::target(24,270)<CloudBank::target(10,270));
  assert(CloudBank::target(300,270)==-4.5f);
  CloudBank bank;
  bank.advance(0xfffffffeu,22.7f,288,39.1f,true);
  bank.advance(48,22.7f,288,39.1f,true);
  assert(bank.travel>255.9f && bank.travel<256.f);
  auto pos=bank.travel;
  bank.advance(98,22.7f,90,90,true);
  assert(bank.travel<pos && pos-bank.travel<.1f);
  assert(bank.cover>39 && bank.cover<42);
  pos=bank.travel;
  bank.advance(148,35,90,60,false);
  assert(bank.travel==pos);
  for(unsigned i=4;i<204;i++) bank.advance(i*50,30,90,90,true);
  assert(bank.velocity>0 && bank.travel>0 && bank.travel<36);
  Canvas a,b;
  bank.cover=100;
  for(unsigned i=0;i<demoLength;i+=50) {
    View v; demo(v,i); a.draw(v);
    drawWeather(a,Weather(i/50%8),i);
    b=a; bank.advance(i,22.7f,288,100,true); bank.draw(b,Weather(i/50%8));
    int changed=0;
    for(int y=0;y<64;y++) for(int x=0;x<64;x++) {
      int k=y*64+x;
      if(a.pixels[k] || y<11 || y>47) assert(a.pixels[k]==b.pixels[k]);
      changed+=(a.pixels[k]!=b.pixels[k]);
    }
    assert(changed>0 && changed<300);
  }
  b=a;bank.cover=0;bank.draw(b,Weather::Clear);
  assert(!memcmp(a.pixels,b.pixels,sizeof(a.pixels)));
  puts("Cloud depth, coverage, wind, continuity, disabled animation and foreground OK");
}
