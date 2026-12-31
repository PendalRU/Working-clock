#include "Scene.hpp"
#include <cassert>
#include <cstring>
#include <cstdio>
static pixel::Scene u;
static pixel::Panel p;
struct Local {int hour=13,minute=25,second=23,day_of_month=15,month=4,day_of_week=5;};
static const char* frame(uint32_t ms){
  return u.render(p,ms,1798675000+ms/1000,int(ms%1000),[](time_t){return Local{};});
}
int main(){
  using pixel::Controls;
  assert(Controls::nightTime(1300,1200,420));
  assert(Controls::nightTime(0,1200,420));
  assert(!Controls::nightTime(420,1200,420));
  assert(!Controls::nightTime(30,0,0));
  assert(Controls::nightTime(100,100,105));
  assert(!Controls::nightTime(105,100,105));
  assert(u.tint(0)==0xa7dff8&&u.tint(3)==0xffbe56);
  u.rare=false;
  constexpr uint32_t origin=0u-5000u;
  u.testEvent(Controls::catPreview,origin);
  assert(!strcmp(frame(origin+4000),"Event preview"));
  pixel::Panel sprite;
  std::fill_n(sprite.pixels,160*120,pixel::Panel::pack(0x003366));
  pixel::nyan::paint(sprite,4000,false);
  auto visible=sprite;
  pixel::dial::Work clock;
  clock.plan(805,805,0,0);
  pixel::dial::colon(visible,23,(origin+4000)%1000);
  pixel::dial::digits(visible,clock.masks);
  int opaque=0,covered=0;
  const auto empty=pixel::Panel::pack(0x003366);
  for(int n=0;n<160*120;n++)if(sprite.pixels[n]!=empty){
    ++opaque;
    covered+=sprite.pixels[n]!=visible.pixels[n];
    assert(visible.pixels[n]==p.pixels[n]);
  }
  assert(opaque>350&&covered>0);
  assert(!strcmp(frame(origin+9999),"Event preview"));
  assert(!strcmp(frame(origin+10000),"Clock")&&!u.eventDemo);
  u.testEvent(Controls::giantsPreview,origin);
  for(unsigned age:{0u,13200u,20559u})assert(!strcmp(frame(origin+age),"Event preview")&&p.opacity==1.f);
  assert(!strcmp(frame(origin+20560),"Clock")&&!u.eventDemo);
  u.rare=true;
  u.data.online=true;u.data.temp=15;u.data.lat=0;u.data.lon=0;
  u.skyEffect(2,0);u.skyEffect(5,1000);
  u.expire(30999);assert(u.effect==5);
  u.expire(31000);assert(u.effect==2);
  uint32_t now=40000;
  for(int mode=0;mode<2;mode++)for(int i=1;i<=(mode?Controls::giantsPreview:13);++i){
    if(mode)u.testEvent(i,now);else u.testCity(i,now);
    for(int age=0;age<27100;age+=130){
      auto name=frame(now+age);
      if(age==0)assert(strcmp(name,"Clock")!=0);
    }
    assert(!u.cityDemo&&!u.eventDemo&&!u.checking);
    now+=30000;
  }
  // Pocket Crew needs no indoor sensors to display the forecast.
  u.data.duration=8;
  u.request=true;
  assert(!strcmp(frame(now),"Weather"));
  assert(!strcmp(frame(now+7999),"Weather"));
  assert(!strcmp(frame(now+8000),"Clock"));
  now+=9000;
  pixel::co2.set(725,now);
  u.request=true;
  assert(!strcmp(frame(now),"Weather"));
  assert(!strcmp(frame(now+8000),"Air Check"));
  assert(!strcmp(frame(now+14000),"Clock"));
  now+=15000;
  u.cues.status(1,80,now);
  frame(now);
  assert(u.cues.vehicleOn);
  u.van=false;u.truck=false;
  frame(now+50);assert(!u.cues.vehicleOn);
  frame(now+100001);assert(!u.cues.connected);
  now+=101000;
  u.alert(crew::AirOut,now);
  assert(!strcmp(frame(now),"Air out"));
  u.alert(crew::Doorbell,now+100);
  assert(!strcmp(frame(now+110),"Doorbell"));
  assert(!strcmp(frame(now+12100),"Air out"));
  u.clearAir();assert(!strcmp(frame(now+12200),"Clock"));
  u.airOnly();assert(!strcmp(frame(now+12400),"Air Check"));
  assert(!strcmp(frame(now+18400),"Clock"));
  u.music(1,now+19000);
  for(unsigned i=19000;i<34000;i+=50){
    auto n=frame(now+i);if(i==22900)assert(!strcmp(n,"Dance"));
  }
  assert(!u.musicOn&&!u.party.active());
  puts("Day/night boundaries, all extra previews, rain timer, independent server status, alerts and dance timeout passed.");
}
