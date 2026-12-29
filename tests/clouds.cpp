#include "Clouds.hpp"
#include <cassert>
#include <cstdio>
#include <cstring>
using namespace crew;
using namespace crew::sky;
int main() {
  assert(cloudCover("unknown",84)==0 && cloudCover("unavailable",84)==0);
  assert(cloudCover("partlycloudy",39.1f)==39.1f && cloudCover("cloudy",NAN)>75);
  assert(cloudCover("clear-night",NAN)==0 && cloudCover("rainy",NAN)>60);
  assert(kmh(10,"m/s")==36 && kmh(10,"km/h")==10 && kmh(NAN,"km/h")==0);
  assert(CloudBank::target(0,288)==0 && CloudBank::target(15,90)<0);
  assert(CloudBank::target(24,270)>CloudBank::target(10,270));
  assert(CloudBank::target(300,270)<=4.5f);
  CloudBank bank;
  bank.advance(0xfffffffeu,22.7f,288,39.1f,true);
  bank.advance(48,22.7f,288,39.1f,true);
  assert(bank.travel>0 && bank.travel<.1f);
  auto pos=bank.travel;
  bank.advance(98,22.7f,90,90,true);
  assert(bank.travel>pos && bank.travel-pos<.1f);
  assert(bank.cover>39 && bank.cover<42);
  pos=bank.travel;
  bank.advance(148,35,90,60,false);
  assert(bank.travel==pos);
  for(unsigned i=4;i<204;i++) bank.advance(i*50,30,90,90,true);
  assert(bank.velocity<0 && bank.travel>220 && bank.travel<256);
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
