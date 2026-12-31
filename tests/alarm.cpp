#include "AlarmArt.hpp"
#include "Beat.hpp"
#include <cassert>
#include <cstring>
#include <cstdio>
using namespace crew;

int main(){
  for(int dow=0;dow<7;dow++){
    assert(Alarm::due(0,dow) && Alarm::due(1,dow));
    assert(Alarm::due(2,dow)==(dow>0 && dow<6));
    assert(Alarm::due(3,dow)==(dow==0 || dow==6));
  }
  Alarm a;
  uint32_t last=0;
  auto tick=[&](uint32_t t,bool on=true,bool valid=true,int minute=420,
                int repeat=0,int day=900,int target=1) {
    return a.tick(t,on,valid,day,2,minute,420,repeat,target,last);
  };
  tick(0,false);tick(0,true,false);tick(0,true,true,419);tick(0,true,true,420,3);
  assert(!last && a.phase==Alarm::Idle && !a.stop());
  uint32_t start=0xfffffff0;
  assert(!tick(start) && a.phase==Alarm::Ring && a.route==1);
  assert(!strcmp(Alarm::destination(a.route),"Speaker 1"));
  a.snooze(start);
  assert(!tick(start+539999,true,false) && a.phase==Alarm::Snooze);
  tick(start+540000,true,false,429,1,900,0);
  assert(a.phase==Alarm::Ring && a.route==1 && a.stop());
  tick(600000);
  assert(a.phase==Alarm::Idle);
  tick(610000,true,true,420,1,901,0);
  assert(a.phase==Alarm::Ring && !a.route);
  assert(!tick(910000,true,false) && a.phase==Alarm::Idle);
  tick(920000,true,true,420,0,902);
  assert(tick(1220000) && a.phase==Alarm::Idle);
  tick(1300000,true,true,420,2,903);
  tick(1300100,false);
  assert(a.phase==Alarm::Idle);
  for(int min=0;min<1440;min++)assert(newYear(true,true,1,1,min/60,min%60)==(min<10));
  assert(!newYear(true,true,12,31,0,0) && !newYear(true,true,1,2,0,0));
  assert(!newYear(true,false,1,1,0,1) && !newYear(false,true,1,1,0,1));
  Canvas c{};alarmIcon(c,0,true,false);assert(c.pixels[(floorY-9)*64+31]==0xfea421);
  alarmIcon(c,900,true,true);assert(c.pixels[(floorY-9)*64+31]==0x679bc1);
  for(int i=0;i<4096;i++)if(i/64<cityTop || i/64>=floorY)assert(!c.pixels[i]);
  int hits=0;
  for(unsigned n=0;n<25600;n++){
    int sample=alertSample(n,1);
    assert(abs(sample)<=10000 && !alertSample(n,0));
    if(n<3200 || n>=15680 || (n>=8000 && n<9920))assert(!sample);
    if(sample)hits++;
  }
  assert(hits>8000);
  Music m;
  m.receive(2,start);m.update(start+11999,true);assert(m.playing);
  m.update(start+12000,true);assert(!m.playing);
  m.receive(1,15000);assert(m.playing);
  m.receive(2,15500);m.update(15501,false);assert(!m.playing);
  m.receive(2,17000);m.receive(0,17001);assert(!m.playing);
  m.receive(7,18000);assert(!m.playing);
  puts("Alarm, timing, repeat, snooze, New Year, tone and music lease OK.");
}
