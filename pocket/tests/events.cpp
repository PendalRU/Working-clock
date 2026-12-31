#include "Scene.hpp"
#include <cassert>
#include <cstring>
#include <cstdio>
static pixel::Panel p;
static pixel::Scene screen;
struct Time {int hour=13,minute=25,second=31,day_of_month=15,month=4,day_of_week=5;};
using pixel::Schedule;
static void busAndWrench(){
  // The old schedule played both in minute 29977956. Use one complete
  // scene per slot even when a flight request arrives during a bus trip.
  for(int minute:{29977783,29977956}){
    pixel::Scene watch;
    watch.data.online=true;
    auto &s=watch.cues;
    const int id=minute==29977783?int(Schedule::Traffic):4;
    int first=-1;
    for(int t=11000;t<42000;t+=50){
      if(t==16000)s.receiveFlight(Schedule::takeoffAt(t,minute,t),"DUBLIN","PARIS",120,5);
      auto label=watch.render(p,t,minute*60+t/1000,t%1000,[](time_t at){
        return Time{1,36,int(at%60),31,12,5};
      });
      assert(!std::strcmp(label,t>=16000&&t<30000?"Flyover":"Clock"));
      if(first<0&&s.live)first=t;
      if(first>=0&&t<first+Schedule::duration(id,s.key)){
        assert(s.live==id && s.liveAge==unsigned(t-first));
        if(t-first==3750 && id==Schedule::Traffic){
          pixel::Panel bus{};
          pixel::visits::traffic(bus,s.key,t-first);
          int matches=0;
          for(int i=95*160;i<116*160;++i)
            matches+=bus.pixels[i] && bus.pixels[i]==p.pixels[i];
          assert(matches>400);
        }
      }else assert(!s.live);
    }
    assert(first>0);
  }
  puts("Separate complete bus and wrench slots, 14s flights");
}
static void fullRuns(){
  int count[26]{}, opportunities=0, previous=-1;
  int gaps[6]{},digits[10]{};
  for(int m=0;m<35*1440;m++){
    const auto key=pixel::visits::mix(m);
    if(!Schedule::opportunity(m))continue;
    int pick=Schedule::pick(m,key,true,true,false,false);
    assert(pick && (previous<0||(m-previous>=2&&m-previous<=5)));
    if(previous>=0)++gaps[m-previous];
    ++digits[m%10];
    assert(Schedule::pick(m,key,false,true,false,false)==Schedule::Traffic);
    assert(!Schedule::pick(m,key,false,false,false,false));
    assert(!Schedule::pick(m,key,true,false,false,false) || pick!=Schedule::Traffic);
    ++opportunities;previous=m;
  }
  assert(opportunities==35*1440*2/7);
  for(int gap=2;gap<=5;++gap)assert(gaps[gap]);
  for(int n:digits)assert(n);
  for(int step:{50,137}){
    Schedule s;
    int last=0,prior=-1;
    uint32_t began=0,ended=0,length=0;
    for(int ms=0;ms<86400000*3;ms+=step){
      const uint32_t now=0xffffc000u+ms;
      const int minute=ms/60000,t=ms%60000;
      s.event(now,minute,t,(minute/60)%24,(ms/3100)%3==1,(ms/3100)%3==2,true,false,false,true,false);
      if(last && now-began>=length){
        assert(!s.live);
        ended=now;last=0;
      }
      if(last)assert(s.live==last && s.liveAge==now-began);
      else if(s.live){
        assert(now-ended>=Schedule::quietMs && s.liveAge==0);
        last=s.live;began=now;
        length=last==Schedule::Coffee?42000-t:Schedule::duration(last,s.key);
        assert(last==2 || last==Schedule::Coffee || (t>=11400 && t+int(length)<=Schedule::clearBy));
        if(last!=2){
          assert(prior<0||minute-prior>=2);
          prior=minute;
        }
        ++count[last];
      }
      if(s.perching(minute))assert(!s.live);
      if(s.perchAt==minute&&t>=19000&&t<19000+step)++count[25];
    }
    assert(!last);
  }
  for(int id:{2,3,4,5,6,7,22,23,24,25})assert(count[id]);
  std::printf("35 days, %d slots, gaps 2–5 minutes; variable frame rates and weather OK\n",opportunities);
}
static void priority(){
  Schedule s;
  auto at=[&](int t){
    s.update(t,true);
    s.event(t,29977783,t,4,false,false,true,false,s.connected,true,false);
    return s.live;
  };
  assert(at(15050)==Schedule::Traffic);
  s.status(1,54,17000);
  assert(at(19000)==Schedule::Traffic && !at(22950) && !at(23700));
  assert(at(23750)==1 && s.vanAt==23700 && s.truckAt==23700);
  assert(at(45000)==1);
  s={};
  assert(at(15050)==Schedule::Traffic);
  s.interrupt(15500);
  assert(!at(16300) && !at(17000));
  s.choose(3,18000);
  assert(at(18100)==3 && !at(25000));
  s={};
  assert(!at(37500));
}
static void breakAndBalloon(){
  for(int m:{29977792,29977693}){
    const bool coffee=m==29977792;
    pixel::Scene view;
    view.data.online=true;
    auto &s=view.cues;
    bool work=false;
    for(int t=10000;t<74000;t+=50){
      if(!coffee&&t==21000)s.receiveFlight(Schedule::takeoffAt(t,m,t),"DUBLIN","PARIS",198,7);
      auto label=view.render(p,t,60*m+t/1000,t%1000,[](time_t at){
        return Time{16,int(at/60%60),int(at%60),30,12,4};
      });
      if(coffee){
        assert(!strcmp(label,"Clock"));
        if(t>=20000&&t<42000)assert(view.party.onBreak() && view.party.full());
        if(t==42000)assert(view.party.assigned);
        for(auto &seat:view.party.seats)work|=seat.busy;
      }else{
        assert(!strcmp(label,t>=38750&&t<52750?"Flyover":"Clock"));
        assert((s.live==Schedule::Sky)==(t>=18050&&t<37450));
      }
    }
    assert((work==coffee)&&!view.party.active());
  }
}
int main(){
  busAndWrench();fullRuns();priority();breakAndBalloon();
  auto clock=[](time_t){return Time{};};
  auto &cue=screen.cues;
  screen.data.online=true;
  cue.alarm("07:30:00");
  assert(cue.alarmHour==7&&cue.alarmMinute==30);
  cue.vehicle("1 offline / Download 57%",0);
  assert(cue.down==1&&cue.progress==57);
  cue.vehicle("Services OK",101);
  assert(!cue.down&&cue.progress==-1);
  cue.receiveAlert("Doorbell",0);
  assert(!cue.shared);
  cue.mirror=true;
  cue.receiveAlert("Doorbell",0);
  assert(cue.shared==16);
  cue.receiveAlert("Clock",0);
  assert(!cue.shared);
  for(int id=1;id<=21;id++){
    cue.choose(id,1000);
    for(uint32_t t=1000;t<=1000u*(1+Schedule::lengths[id]);t+=100){
      if(id==21&&t==1500)pixel::noticeTap(500,false);
      auto state=screen.render(p,t,1798675000+t/1000,t%1000,clock);
      if(t<5000)assert(strcmp(state,id==21?"Tap check":"Scene preview")==0);
      if(id==Schedule::Coffee && t==7000)assert(screen.party.onBreak()&&screen.party.full());
      if(id==Schedule::Coffee && t==10000)assert(screen.party.assigned);
    }
    assert(cue.choice==0);
  }
  cue.receiveFlight(0,"","",90,3); assert(!cue.flying);
  cue.receiveFlight(0,"","LONDON",90,3); assert(cue.flying);
  cue.update(14000,true); assert(!cue.flying);
  puts("21 silent previews, auto-return and local event gates passed");
}
