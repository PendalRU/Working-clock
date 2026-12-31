#pragma once
#include "CityLife.hpp"
#include "PerchArt.hpp"

namespace crew::city {
// A visit outlives its eight-second slot in the street scheduler. Use
// monotonic time for the bird, even when the clock's date changes.
struct Visit {
  bool active=false, leaving=false, right=true;
  int species=0,digit=0,bar=scene::A;
  uint32_t started=0,stay=0,launched=0;
  static constexpr uint32_t approachMs=2200, escapeMs=1800;

  static bool visible(const View& v,int d,int slot) {
    return (d<2?v.hour:v.minute) &&
      (scene::format(v.live.hour,v.live.minute).digits[d] & (1<<slot));
  }
  bool land(const View& v,uint32_t start,uint32_t seed,bool test) {
    // Sample actual lit sockets, including the bottom of 0, but never
    // try to balance on a vertical stroke of 1.
    constexpr int shelves[]={scene::A,scene::G,scene::D};
    int options[12],count=0;
    for(int k=0;k<3;++k)for(int d=0;d<4;++d){
      // Reserve the header above the hour tens for the outside temperature.
      if(d==0 && shelves[k]==scene::A)continue;
      if(visible(v,d,shelves[k]))options[count++]=4*k+d;
    }
    if(!count)return false;
    int choice=options[seed%count];
    if(test){
      // Repeating Birds cycles both species and preferred height.
      for(int i=0;i<count;++i){
        int option=options[(seed+i)%count];
        if(option/4==int(seed%3)){choice=option;break;}
      }
    }
    digit=choice%4;bar=shelves[choice/4];
    species=test?seed%3:(seed>>8)%3;
    right=digit<2;
    started=start;stay=test?uint32_t(length(Birds))-escapeMs:80000u+hash(seed)%110001u;
    leaving=false;active=true;
    return true;
  }
  bool disturbed(const View& v)const {
    if(!visible(v,digit,bar))return true;
    if(v.phase<0 || scene::format(v.before.hour,v.before.minute).digits[digit]==
                    scene::format(v.after.hour,v.after.minute).digits[digit])return false;
    Plan p(v);
    for(int i=0;i<p.count;++i){
      auto& j=p.crew[i];
      if(j.digit==digit && p.position(j,v.phase)>=-4)return true;
    }
    return false;
  }
  void draw(Canvas& c,const View& v,uint32_t now,bool label=false) {
    if(!active)return;
    const uint32_t age=now-started;
    if(!leaving && (age>=stay || disturbed(v))) {
      launched=age>=stay?started+stay:now;
      leaving=true;
    }
    const uint32_t elapsed=now-launched;
    if(leaving && elapsed>=escapeMs){active=false;return;}
    const int x=digitX[digit]+6,feet=offY[bar]-2;
    const bool flying=leaving || age<approachMs;
    float cx=x;int y=feet;
    if(flying){
      // Take the long way across the face. The last few frames of the
      // approach slow down and drop the feet onto the illuminated edge.
      float u=leaving?float(elapsed)/escapeMs:1.f-float(age)/approachMs;
      float travel=u*(.4f+.6f*u);
      float edge=(right==leaving)?70.f:-6.f;
      cx+=(edge-x)*travel;
      y=mix(feet,11,ease(fminf(1.f,u*1.65f)))-int(lroundf(2*sinf(u*6.28f)));
    }
    drawBird(c,species,cx,y,right,flying,age,256,label);
  }
};

struct Perch {
  Visit live{},sample{};
  uint32_t next=0,lastSlot=UINT32_MAX,lastPreview=UINT32_MAX;
  bool solo=false,previewSolo=false;
  void draw(Canvas& c,const View& v,Frame& street,uint32_t now,uint32_t minute,
            bool enabled,bool preview) {
    if(preview){
      const uint32_t start=now-uint32_t(street.age);
      if(!next || start!=lastPreview){
        lastPreview=start;
        sample={};
        previewSolo=sample.land(v,start,next++,true);
      }
      if(previewSolo)street.scene=Live;
      sample.draw(c,v,now);
      return;
    }
    if(!enabled){live={};return;}
    if(street.scene==Birds){
      if(lastSlot!=minute){
        lastSlot=minute;
        const uint32_t seed=hash(minute+451u);
        // Keep some of the original flyovers. Never evict a perched
        // bird if the next slot happens to be in the following minute.
        solo=live.active || ((seed>>30) && live.land(v,now-street.age,seed,false));
      }
      if(solo)street.scene=Live;
    }
    if(live.active && live.bar==scene::A && street.flight() && street.origin.name[0]){
      // Draw the label once above the perched bird without hiding the flight.
      FlightLabel::departure(c,street.origin.name,street.age,0);
      street.labelDrawn=true;
    }
    live.draw(c,v,now,street.labelDrawn && street.age>=180 && street.age<=length(Plane)-180);
  }
};
inline Perch perch;
} // namespace crew::city
