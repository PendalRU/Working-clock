#include "QuadFace.hpp"
#include <cassert>
#include <cstdio>
#include <set>

namespace {
using pixel::Schedule;
using crew::city::life;
constexpr int balloonMinute=29977693;
constexpr int flightMs=14000;
constexpr char from[]="DUBLIN",to[]="PARIS";
constexpr uint32_t base=0u-25000u; // millis() wraps during a deferred flight.

void replay(int minute,int request,int takeoff,bool rare,bool balloon){
  life={};
  crew::events::director={};
  quad::Face face,reference;
  quad::Inputs i;
  i.minute=minute;i.rare=rare;i.traffic=false;i.clouds=false;
  crew::View view;
  view.live={(minute/60+1)%24,minute%60,0,30,12,3};
  view.horizon.sun.altitude=30;
  pixel::Panel frame{},expected{};
  const int begin=Schedule::startAt(pixel::visits::mix(minute));
  const int end=begin+19400;
  // Sample the real frame interval and both sides of the sub-frame edges.
  std::set<int> samples={begin,begin+1,end-1,end,request,takeoff-1,takeoff,
                         takeoff+7000,takeoff+flightMs-1,takeoff+flightMs};
  for(int t=11000;t<55000;t+=50)samples.insert(t);
  for(int t:samples){
    i.t=t;i.now=base+t;view.live.second=t/1000;
    if(t==request){
      auto launch=Schedule::takeoffAt(i.now,minute,t);
      assert(launch==base+takeoff);
      life.pass(launch,245,to,3,from);
    }
    life.update(i.now);
    face.render(frame,view,i);
    const bool reserved=t>=request&&t<takeoff+flightMs;
    const bool airborne=t>=takeoff&&t<takeoff+flightMs;
    const bool visiting=rare&&balloon&&t>=begin&&t<end;
    assert(life.flying==reserved);
    if(reserved)assert(life.flightAt==base+takeoff);
    assert((life.flying&&i.now-life.flightAt<flightMs)==airborne);
    assert((face.cues.live==Schedule::Sky)==visiting);
    if(visiting){
      assert(face.cues.key%64<3&&face.cues.liveAge==uint32_t(t-begin));
      assert(!airborne);
    }
    // The calendar must remain visible for the entire wait, then fade
    // in the actual origin on the same timeline as the plane.
    reference.backdrop(expected,view,i,crew::city::Live,crew::events::Live,0);
    if(t==takeoff+7000){
      pixel::flight(expected,7000,from,to,3,false,false);
      // Sample the fuselage in the centre gap, excluding the colon.
      for(int y=46;y<=58;++y)for(int x:{74,75,76,77,82,83,84,85})
        assert(frame.at(x,y)==expected.at(x,y));
    }
    reference.calendar(expected,view,true,airborne?from:nullptr,airborne?t-takeoff:0);
    for(int y=0;y<14;++y)for(int x=16;x<144;++x)
      assert(frame.at(x,y)==expected.at(x,y));
  }
}

void cancel(bool alert){
  life={};
  quad::Face face;
  quad::Inputs i;
  i.minute=balloonMinute;
  crew::View v;
  pixel::Panel p{};
  life.pass(Schedule::takeoffAt(base+20000,i.minute,20000),120,to,3,from);
  assert(life.flying&&int32_t(life.flightAt-(base+20000))>0);
  for(int t:{21000,23000,40000,49000}){
    i.now=base+t;i.t=t;
    life.update(i.now);
    if(t==23000&&alert){
      // Same reset as the ESPHome notice screen, before native rendering.
      life.test(0,i.now);
      face.reset();
    }else{
      i.night=t==23000;
      face.render(p,v,i);
    }
    assert(life.flying==(t<23000));
  }
}
}

int main(){
  const auto seed=pixel::visits::mix(balloonMinute);
  assert(seed%64<3&&Schedule::opportunity(balloonMinute));
  for(bool rare:{false,true}){
    // Flight requests observed at 20:14, 20:36 and 20:54 on Dec 30.
    replay(29977634,15175,15175,rare,false);
    replay(29977656,19649,36340,rare,true);
    replay(29977674,23748,23748,rare,false);
    replay(balloonMinute,16000,16000,rare,false);
    replay(balloonMinute,20000,38726,rare,true);
    replay(balloonMinute,37425,38726,rare,true);
    replay(balloonMinute,39000,39000,rare,true);
  }
  cancel(false);cancel(true);
  puts("Quad flights: replay, exact 14s, sky exclusion, origin timing, rollover and cancellation OK");
}
