#include "Moon.hpp"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <ctime>
using namespace crew;

int main() {
  // Primary phases in UT from the US Naval Observatory.
  // https://aa.usno.navy.mil/calculated/moon/phases?date=2026-11-01&format=p&nump=56&submit=Get+Data
  struct Event {int year,month,day,hour,minute;};
  constexpr Event events[]={
    {2026,12,9,0,52},{2026,12,17,5,42},{2026,12,24,1,28},{2026,12,30,18,59},
    {2027,1,7,20,24},{2027,1,15,20,34},{2027,1,22,12,17},{2027,1,29,10,55},
    {2027,4,6,23,51},{2027,4,13,22,56},{2027,4,20,22,27},{2027,4,28,20,18},
    {2027,8,2,10,5},{2027,8,9,4,54},{2027,8,17,7,29},{2027,8,25,2,27}
  };
  float worst=0;
  int i=0;
  for(const auto& e:events){
    tm utc{};
    utc.tm_year=e.year-1900;utc.tm_mon=e.month-1;utc.tm_mday=e.day;
    utc.tm_hour=e.hour;utc.tm_min=e.minute;
    float phase=moonPhase(timegm(&utc));
    assert(phase>=0 && phase<1);
    float error=fabsf(remainderf(phase-.25f*(i++%4),1.f))*360.f;
    assert(error<.4f);
    worst=fmaxf(worst,error);
  }
  for(int y=-1;y<8;++y)for(int x=-1;x<8;++x){
    bool disk=(x-3)*(x-3)+(y-3)*(y-3)<=10;
    assert(!moonPixel(-1,x,y));
    uint32_t previous=0;
    for(int q=0;q<=128;++q){
      float phase=q/256.f;
      uint32_t color=moonPixel(phase,x,y);
      assert(bool(color)==disk);
      assert(color==moonPixel(1.f-phase,6-x,y));
      assert(color>=previous && color<=0xffffff);
      previous=color;
    }
  }
  assert(moonPixel(0,0,3)>moonPixel(0,3,3));
  assert(moonPixel(.03f,6,3)>moonPixel(.03f,0,3));
  assert(moonPixel(.25f,5,3)==moonPixel(.5f,5,3));
  assert(moonPixel(.25f,1,3)==moonPixel(0,1,3));
  assert(moonPixel(.75f,1,3)>moonPixel(.75f,5,3));
  printf("%d USNO lunar phases, worst error %.3f degrees, 7x7 disk and crescent orientation OK\n",i,worst);
}
