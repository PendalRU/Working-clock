#include "Notices.hpp"
#include "AirReport.hpp"
#include <cassert>
#include <cstring>
#include <cstdio>
using namespace crew;
int main() {
  Notices q;
  assert(q.tick(0,12,true)==None);
  q.push(AirOut,0);q.push(AirOut,9000);q.push(WashDone,11000);
  assert(q.tick(11999,12,true)==AirOut);
  assert(q.tick(12000,12,true)==WashDone && !q.elapsed(12000));
  assert(q.tick(24000,12,true)==None);
  q.push(AirOut,30000);q.push(Welcome,30100);q.push(AirOK,30300);
  assert(q.tick(30301,12,true)==Welcome);
  assert(q.tick(42100,12,true)==AirOK);
  q.clearAir(42101);assert(q.tick(42102,12,true)==None);
  q.push(Welcome,45000);q.push(AirOut,45001);q.clearAir(45002);
  assert(q.tick(45003,12,true)==Welcome);
  assert(q.tick(57000,12,true)==None);
  q.push(Washing,58000);q.push(WashDone,58002);
  assert(q.tick(58003,12,true)==WashDone);
  q.push(Welcome,58005);
  assert(q.tick(58010,12,false)==None && q.tick(58011,12,true)==None);
  q.push(AirOut,0);q.push(DoorOpen,1);q.push(DryerDone,2);q.push(WashDone,3);q.push(Welcome,4);
  assert(q.tick(4,30,true)==Welcome && q.tick(30004,30,true)==AirOut);
  assert(q.tick(60004,30,true)==None);
  q.push(DoorOpen,UINT32_MAX-4000);
  assert(q.tick(998,5,true)==DoorOpen && q.tick(999,5,true)==None);
  q.push(Welcome,0);q.push(AirCheck,500);
  assert(q.tick(900,12,true)==Welcome);
  assert(q.tick(12000,12,true)==AirCheck);
  assert(q.tick(24000,12,true)==None);
  q.push(DryerDone,1);q.push(AirCheck,5);
  assert(q.tick(6,12,true)==AirCheck && q.tick(12005,12,true)==DryerDone);
  q.clear();
  assert(!strcmp(Notices::label(AirCheck),"Air Check"));
  assert(!strcmp(Notices::label(Doorbell),"Doorbell"));
  assert(!strcmp(Notices::label(13),"Display off"));
  assert(!strcmp(Notices::label(12),"Dance") && !strcmp(Notices::label(11),"Alarm"));
  assert(!strcmp(Notices::label(10),"Preview") && !strcmp(Notices::label(-1),"Clock"));
  for(auto item:{Washing,DoorOpen,DryerDone,AirOut,Welcome,AirCheck})q.push(item,0);
  q.push(Doorbell,100);
  assert(q.tick(101,5,true)==Doorbell);
  q.push(Doorbell,3500);
  assert(q.tick(8499,5,true)==Doorbell);
  assert(q.tick(8500,5,true)==Welcome);
  assert(q.tick(13500,5,true)==AirCheck);
  assert(q.tick(18500,5,true)==Washing);
  assert(q.tick(23500,5,true)==DoorOpen);
  assert(q.tick(28500,5,true)==DryerDone);
  assert(q.tick(33500,5,true)==AirOut);
  assert(q.tick(38500,5,true)==None);
  q.push(Doorbell,UINT32_MAX-4000);
  q.push(Welcome,UINT32_MAX-3000);
  assert(q.tick(998,5,true)==Doorbell && q.tick(999,5,true)==Welcome);
  q.push(Doorbell,1100);
  assert(q.tick(1150,5,false)==None && q.tick(1151,5,true)==None);
  Canvas visitor,ajar;
  drawNotice(visitor,Doorbell,0);
  drawNotice(ajar,DoorOpen,0);
  assert(memcmp(ajar.pixels,visitor.pixels,sizeof(ajar.pixels)));
  Canvas report;
  drawAirReport(report,0,-1,-1000,-1,-1);
  Canvas live;
  for(int n:{0,1,599,950,1250,50000}){
    drawAirReport(live,300,n,n==50000?-599:259,n==0?0:100,1200);
    assert(memcmp(report.pixels,live.pixels,sizeof(live.pixels))!=0);
  }
  for(unsigned i=1;i<=Doorbell;++i) {
    if(i==AirCheck)continue;
    Canvas frame,first;
    drawNotice(first,i,0);
    int area=0,changes=0;
    for(auto c:first.pixels)if(c)++area;
    assert(area>250 && area<3700);
    for(int ms=0;ms<30000;ms+=50){
      drawNotice(frame,i,ms);
      if(memcmp(frame.pixels,first.pixels,sizeof(frame.pixels))!=0)++changes;
    }
    assert(changes>350);
    drawNotice(frame,i,0);
    assert(!memcmp(frame.pixels,first.pixels,sizeof(frame.pixels)));
  }
  puts("Eight silent scenes plus Air Check, 4800 frames, deduplication, quiet mode, expiry, priority and uptime wrap OK");
}
