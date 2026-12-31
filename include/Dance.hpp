#pragma once
#include "Party.hpp"
#include "Beat.hpp"

namespace crew {
// Playback ends immediately. The visible workers walk off after a stop.
struct DanceStage {
  static constexpr int entrance=1600, quiet=430;
  int presence[4]{};
  bool booked=false,initialized=false;
  int prevPhase=-1;
  uint32_t last=0,lastMusic=0,started=0;
  bool active() const {
    return booked || presence[0] || presence[1] || presence[2] || presence[3];
  }
  bool full() const {
    for(int a:presence)if(a<entrance)return false;
    return true;
  }
  static int street(int i,int p){
    int from=i<2?-8:71;
    int delay=(i==0 || i==3?690:0)+(i>1?95:0);
    return mix(from,Plan::home(i),progress(p,delay,entrance-30));
  }
  void draw(Canvas& c,const View& current,uint32_t now,bool playing){
    draw(c,current,now,playing,[](Canvas&){});
  }
  template<class DrawSky>
  void draw(Canvas& c,const View& current,uint32_t now,bool playing,DrawSky&& background){
    if(!initialized)started=now;
    const uint32_t age=now-started;
    const Rhythm beat(age);
    uint32_t dt=initialized?now-last:0;
    initialized=true;
    last=now;
    if(playing)lastMusic=now;
    if(dt>220)dt=220;
    bool stay=playing || (active() && now-lastMusic<quiet);
    View v=current;
    if(v.phase<0)booked=false;
    else if(prevPhase<0 || prevPhase>v.phase)booked=full() && stay && v.phase<750;
    // A track may start during the quiet lead-in to a local job. Once an
    // ordinary crew has appeared we never replace it in flight.
    if(!booked && v.phase>=0 && v.phase<early && full() && stay){
      Plan pending(v);
      if(!pending.bridges && v.phase<pending.firstGate)booked=true;
    }
    prevPhase=v.phase;
    v.performers=booked;
    Plan plan(v);
    c.base(v,plan);
    int assigned=0,busy=0;
    auto reserve=[&](int role,const Pose& p){
      int bit=1<<(plan.owner[role]-1);
      assigned|=bit;
      if(!p.dancing)busy|=bit;
    };
    if(booked){
      for(int i=0;i<plan.count;++i)
        if(plan.owner[i])reserve(i,plan.pose(plan.crew[i],v.phase));
      for(int i=0;i<plan.total;++i){
        auto& m=plan.moves[i];
        if(m.porter>=0 && plan.owner[Plan::porterId(m)])
          reserve(Plan::porterId(m),plan.porter(m,v.phase));
      }
    }
    int gate=plan.firstGate<early?plan.firstGate:early;
    bool canJoin=v.phase<0 || booked || (v.phase+entrance-presence[0]<gate && !plan.bridges);
    int maxPresence=0;
    for(int i=0;i<4;i++){
      int& p=presence[i];
      if((assigned&(1<<i)) && (v.phase<turn || (busy&(1<<i))))p=entrance;
      else if(stay && canJoin) {
        p+=dt;
        if(p>entrance)p=entrance;
      } else {
        p-=int(dt);
        if(p<0)p=0;
      }
      if(p>maxPresence)maxPresence=p;
    }
    float fade=ease(progress(maxPresence,0,500));
    if(!playing)fade*=1.f-ease(progress(int(now-lastMusic),0,1000));
    party::lights(c,now,playing?beat.lift:0,fade,beat.count,background);
    for(int i=0;i<4;i++){
      if(!presence[i] || (busy&(1<<i)))continue;
      if(presence[i]>=entrance){
        // A short ripple along the line, with no accumulated drift.
        const Rhythm step(age,30*i);
        party::dancer(c,Plan::home(i),i,playing?step.lift:0,step.count);
      }
      else {
        int dir=(i<2?1:-1)*(stay && canJoin?1:-1);
        int step=((now/(125+i*8)+i)&1)?1:-1;
        c.worker(street(i,presence[i]),floorY,dir,step,false,false,
                 Gesture::Still,false,Persona::Builder,{},v.lively);
      }
    }
    c.crewScene(plan,v);
  }
};
inline DanceStage stage;
} // namespace crew
