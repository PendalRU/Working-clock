#include "Events.hpp"
#include <cassert>
#include <cstring>

using namespace crew;
using namespace crew::events;

namespace {
View face(uint32_t minute,int t){
  View v;
  auto local=[](int64_t sec) {
    return Clock{int(sec/3600%24),int(sec/60%60),int(sec%60),15,4,0};
  };
  realTime(v,int64_t(minute)*60+t/1000,t%1000,true,local);
  return v;
}

void inspection(){
  int visits=0,allFour=0;
  for(uint32_t day=21000;day<21060;++day){
    for(int hour=1;hour<24;++hour){
      uint32_t minute=day*1440+hour*60;
      auto v=face(minute,0);
      bool scheduled=Slot(minute,0,v,true,false).inspection>=0;
      assert(scheduled==(day%3==0 && inspectionHour(day)==hour));
      if(!scheduled)continue;
      ++visits;
      assert(hour>=16 && hour<=20);
      auto a=scene::format(v.before.hour,v.before.minute);
      auto b=scene::format(v.after.hour,v.after.minute);
      int changes=0;
      for(int digit=0;digit<4;++digit)changes+=a.digits[digit]!=b.digits[digit];
      assert(changes>=3);
      allFour+=changes==4;
      assert(Slot(minute,0,v,false,false).inspection<0);
      assert(Slot(minute,0,v,true,true).inspection<0);
      v.minute=0;
      assert(Slot(minute,0,v,true,false).inspection<0);
      Director d;
      d.report.receive(1,63,0);
      for(int ms=0;ms<40000;ms+=50){
        int t=(ms+39000)%60000;
        uint32_t m=minute-(ms<21000);
        auto job=face(m,t);
        assert(d.blocked(m,t,job,true,true,true,false));
        auto f=d.schedule(ms,m,t,job,true,true,true,true,true,false);
        assert((f.kind==Street::Boss)==(ms>=5000 && ms<36000));
        if(f.kind==Street::Boss){
          assert(f.age==ms-5000 && f.vanAge==2000 && f.truckAge==2000 && f.percent==63);
          if(f.age==25000 || f.age==26000){
            Canvas art;
            f.paintBack(art);
            int green=0;
            for(auto ink:art.pixels)green+=ink==0x058c4d;
            assert(green==(f.age==25000?0:5));
            assert(job.phase<0);
          }
        }else if(ms>=2000 && ms<3000){
          assert(f.vanAge==2000 && f.truckAge==2000);
        }else if(ms>=38000){
          assert(f.vanAge==2000 && f.truckAge==2000);
        }
      }
    }
  }
  assert(visits==20 && allFour>0 && allFour<visits);
}

void barPreviews(){
  for(auto mode:{BarIn,BarOut}){
    Director d;
    constexpr uint32_t start=0xffffff00u;
    d.test(mode,start);
    Clock date{5,34,11,26,6,4};
    int seen=0;
    for(int age=0;age<15000;age+=20){
      d.update(start+age,false);
      assert(d.preview==mode);
      View v;
      v.lively=false;
      d.previewClock(v,start+age,&date);
      assert(v.live.day==26 && v.live.month==6 && v.demo && v.lively && v.drops);
      Plan p(v);
      Canvas frame;
      frame.draw(v);
      if(v.phase<0)continue;
      auto check=[&](Pose a){
        if(a.spill<0)return;
        assert((v.phase>=turn)==(mode==BarOut));
        seen+=20;
      };
      for(int k=0;k<p.count;++k)check(p.pose(p.crew[k],v.phase));
      for(int k=0;k<p.total;++k)if(p.moves[k].porter>=0)check(p.porter(p.moves[k],v.phase));
    }
    assert(seen==Plan::recoveryMs);
    d.update(start+15000,false);
    assert(d.preview==Live && !d.report.connected);
  }
}

void serviceLayers(){
  Director d;
  constexpr uint32_t start=0xffff0000u;
  int foreground=0;
  // Both bays stay full over two minute changes, mid-transfer updates
  // and a millisecond counter wrap. No reserved crew age or lane resets.
  for(int ms=0;ms<141000;ms+=100){
    int t=(ms+38000)%60000;
    uint32_t m=30240200+(ms+38000)/60000;
    auto v=face(m,t);
    uint32_t now=start+ms;
    if(ms%1000==0)d.report.receive(1,ms/2000,now);
    d.update(now,false);
    assert(d.blocked(m,t,v,false,true,true,true));
    auto f=d.schedule(now,m,t,v,true,true,false,true,true,true);
    assert(f.vanAge==std::min(ms,2000) && f.truckAge==std::min(ms,2000));
    assert(f.percent==ms/2000);
    if(v.phase>=0){
      Plan plan(v);
      Canvas plain,layer;
      plain.base(v,plan);
      layer=plain;
      f.paintBack(layer);
      int background=0;
      for(int k=0;k<4096;++k)if(plain.pixels[k]!=layer.pixels[k]){
        assert(k/64>=cityTop && k/64<=floorY);
        ++background;
      }
      assert(background>150);
      Canvas base=plain;
      plain.crewScene(plan,v);
      layer.crewScene(plan,v);
      f.paint(layer);
      for(int k=0;k<4096;++k)if(base.pixels[k]!=plain.pixels[k]){
        assert(plain.pixels[k]==layer.pixels[k]);
        if(k/64>=cityTop)++foreground;
      }
    }
  }
  assert(foreground>200);
}

void completeInterludes(){
  Director d;
  city::Life life;
  constexpr uint32_t first=21000u*1440;
  int previous=0,nextAge=0,span=0,counts[40]{};
  // Drive the same arbitration path as the LED panel over three days.
  // A new scene must enter at its start and finish before the next one.
  for(uint32_t m=first;m<first+3*1440;++m){
    for(int t=0;t<60000;t+=100){
      uint32_t now=0xffff0000u+(m-first)*60000u+t;
      auto v=face(m,t);
      v.horizon.sun.altitude=-12;
      auto f=d.interlude(life,now,m,t,v,true,true,true,true,true,true,false);
      int current=0,age=0,duration=0;
      auto claim=[&](int kind,int ms,int total){
        assert(!current && ms>=0 && ms<total);
        current=kind;age=ms;duration=total;
      };
      if(f.street.scene!=city::Live)
        claim(int(f.street.scene),f.street.age,city::length(f.street.scene));
      if(f.event.kind!=Street::None)
        claim(20+int(f.event.kind),f.event.age,length(f.event.kind));
      if(f.event.sparks.age>=0)
        claim(30+int(f.event.sparks.shower),f.event.sparks.age,
              f.event.sparks.shower?Sparks::showerMs:Sparks::singleMs);
      if(previous && nextAge<span)assert(current==previous && age==nextAge);
      else if(current){
        assert(age<100);
        ++counts[current];
      }
      if(current && current!=20+int(Street::Boss))assert(v.phase<0);
      previous=current;nextAge=age+100;span=duration;
    }
  }
  for(int id:{int(city::Taxi),int(city::Bus),int(city::Bike),int(city::Saucer),
              int(city::Rex),int(city::Birds),20+int(Street::Tool),20+int(Street::Boss),
              20+int(Street::Balloon),20+int(Street::Robot),30,31})assert(counts[id]>0);
}

void interruptedStreet(){
  constexpr uint32_t first=21000u*1440;
  for(uint32_t m=first;m<first+1440;++m){
    Director d;
    city::Life life;
    int start=-1;
    for(int t=0;t<60000;t+=50){
      uint32_t now=0xffffb000u+t;
      auto v=face(m,t);
      if(start>=0){
        // All three inputs can change while a bus is in view.
        if(t==start+500){
          d.report.receive(1,52,now);
          life.pass(now,90,"PARIS",3,"DUBLIN");
        }
        v.snowy=t>=start+500;
      }
      auto f=d.interlude(life,now,m,t,v,true,true,true,true,true,true,false);
      if(start<0 && f.street.scene==city::Bus)start=t;
      if(start<0)continue;
      assert(f.snowMs<0 && f.event.kind==Street::None && f.event.sparks.age<0);
      auto sky=life.skyFrame(now,f.street);
      assert(sky.flight()==(t>=start+500 && t<start+500+city::length(city::Plane)));
      if(t<start+city::length(city::Bus)){
        assert(f.street.scene==city::Bus && f.event.vanAge<0 && f.event.truckAge<0);
      }else{
        assert(f.street.scene==city::Live && f.event.vanAge>=0 && f.event.truckAge>=0);
      }
    }
    if(start>=0)return;
  }
  assert(false);
}

void snowSlot(){
  constexpr uint32_t first=21000u*1440;
  int guests=0;
  for(uint32_t m=first;m<first+1440;++m){
    bool guest=visitor(21000,m-first)!=Street::None;
    if(!guest && m>first+1)continue;
    Director d;
    city::Life life;
    for(int t=0;t<50000;t+=50){
      auto v=face(m,t);
      v.snowy=guest || t<7000;
      if(!guest && t==7000)d.report.receive(1,-1,t);
      auto f=d.interlude(life,t,m,t,v,true,true,true,true,true,true,false);
      if(guest){
        assert(f.snowMs<0);
        guests+=f.event.kind!=Street::None && f.event.age==0;
      }else{
        assert((f.snowMs>=0)==(t>=5000 && t<18100));
        if(t>=15500 && t<18100)assert(f.snowMs==45900+t-15500);
        assert((f.event.vanAge>=0)==(t>=18100));
      }
    }
  }
  assert(guests>=3);
}
}

int main(){
  assert(lean(29.99f,90)==0 && lean(30,90)==-1 && lean(35,270)==1);
  assert(!lean(NAN,25) && !lean(35,NAN) && !lean(32,-1));
  assert(lean(sky::kmh(9,"m/s"),90)==-1);
  // Whole local days. Suppress artificial traffic generation while busy.
  inspection();
  barPreviews();
  serviceLayers();
  completeInterludes();
  interruptedStreet();
  snowSlot();
  int days=0,robots=0,balloons=0,tools=0,showers=0;
  for(uint32_t day=21000;day<21060;++day){
    ++days;
    for(int minute=0;minute<1440;++minute){
      auto visit=visitor(day,minute);
      assert(visit!=Street::Boss);
      robots+=visit==Street::Robot;
      balloons+=visit==Street::Balloon;
      tools+=visit==Street::Tool;
      auto sky=nightSky(day,minute,22000);
      showers+=sky.shower;
      if(sky.shower)assert(minute>=23*60);
    }
  }
  assert(robots==days && balloons==days && tools>160 && showers==days/2);
  Director d;
  View v;
  v.live={23,50,5,30,12,3};
  v.before=v.after=v.live;
  v.horizon.sun.altitude=-12;
  v.outsideTemp=4;
  for(int mode=1;mode<=Wind;++mode){
    d.test(mode,0xfffffa00u);
    int visible=0;
    for(uint32_t ms=0;ms<=32000;ms+=40){
      uint32_t now=0xfffffa00u+ms;
      d.update(now,false);
      auto f=d.example(now);
      Canvas c;
      c.draw(v);
      auto before=c;
      f.paintBack(c);
      f.paint(c);
      int lit=0;
      for(int k=0;k<4096;++k)if(c.pixels[k]!=before.pixels[k]){
        assert(k/64>=11 && k/64<=floorY);
        if(mode==Star || mode==Shower || mode==Balloon)assert(!before.pixels[k]);
        if(mode==Balloon)assert(k/64<cityTop);
        ++lit;
      }
      visible+=lit>0;
    }
    assert(d.preview==Live && (mode==Wind || visible>=19));
  }
  d.test(Truck,100);
  d.update(110,true);
  assert(d.preview==Live && d.report.percent==-1);
  d.report.receive(1,23,1000);
  d.report.receive(42,5,1010);
  d.report.receive(0,101,1020);
  assert(d.report.down==1 && d.report.percent==23);
  auto run=[&](int t,bool van=true,bool truck=true){
    return d.schedule(t,30300001+t/60000,t%60000,v,true,true,true,van,truck,true);
  };
  auto enter=run(4200);
  assert(enter.vanAge==0 && enter.truckAge==0);
  auto halfway=run(5200);
  assert(halfway.vanAge==1000 && halfway.truckAge==1000);
  auto parked=run(6200);
  assert(parked.vanAge==2000 && parked.truckAge==2000 && parked.percent==23);
  d.report.receive(1,45,21000);
  auto loaded=run(21000);
  assert(loaded.percent==45 && loaded.truckAge==2000 && loaded.vanAge==2000);
  d.report.receive(0,100,21500);
  assert(run(21500).percent==100);
  auto done=run(23600);
  assert(done.vanAge<0 && done.truckAge==2000);
  assert(run(25600).truckAge<0);
  d.report.receive(1,-1,27000);
  assert(run(27000).vanAge==0);
  assert(run(30000).vanAge==2000);
  assert(run(31000,false).vanAge==length(Street::Rescue)-1000);
  assert(run(31500).vanAge==1500);
  assert(run(33000).vanAge==2000);
  assert(run(126999).vanAge==2000);
  run(127000);
  assert(!d.report.connected && d.report.down==-1 && d.report.percent==-1);
  assert(run(130000).vanAge<0);
  d.report.receive(2,89,0xffffa000u);
  d.report.expire(0xffffa000u+99999);
  assert(d.report.connected);
  d.report.expire(0xffffa000u+100000);
  assert(!d.report.connected);

  // No dispatch on missing data, disabled switches or interrupted previews.
  d={};
  d.report.receive(1,20,2000);
  for(int m=0;m<1440;++m){
    v.live.hour=m/60;
    v.live.minute=m%60;
    for(bool enabled:{false,true}){
      auto f=d.schedule(4650,30240000+m,4650,v,enabled,true,false,false,false,false);
      assert(f.kind==Street::None && f.sparks.age<0 && f.vanAge<0 && f.truckAge<0);
    }
  }
  puts("60 days of inspections, clipboard after repairs, parked vehicles behind the crew, airborne balloon, rollover OK");
}
