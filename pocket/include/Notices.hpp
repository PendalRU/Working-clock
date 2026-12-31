#pragma once
#include <stdint.h>

namespace crew {
enum Notice : uint8_t { None, AirOut, AirOK, WashDone, Welcome, Washing, DryerDone, DoorOpen, AirCheck, Doorbell };

// Local, volatile queue. Never replay a past event after losing power or Wi-Fi.
// One entry per topic, even when several sources report the same transition.
class Notices {
  struct Entry { Notice id; uint32_t received; };
  static constexpr int capacity=7;
  Entry queue[capacity]{};
  int count=0;
  uint32_t started=0;
  static int topic(Notice id) {
    return id==AirOK?int(AirOut):id==Washing?int(WashDone):int(id);
  }
  static int priority(Notice id) {
    return id==Doorbell?3:id==Welcome?2:id==AirCheck?1:0;
  }
  void erase(int i,uint32_t now) {
    for(int j=i+1;j<count;++j)queue[j-1]=queue[j];
    --count;
    if(i==0)started=now;
  }
public:
  void clear(){count=0;}
  void clearAir(uint32_t now){
    for(int i=0;i<count;++i)if(topic(queue[i].id)==AirOut){erase(i,now);return;}
  }
  void push(Notice id,uint32_t now) {
    if(id<AirOut || id>Doorbell)return;
    for(int i=0;i<count;++i)if(topic(queue[i].id)==topic(id)){
      if(queue[i].id==id && id!=Doorbell)return;
      queue[i]={id,now};
      if(i==0)started=now;
      return;
    }
    if(count==capacity)return;
    // Ring immediately, retaining displaced scenes in their original order.
    int pos=0;
    while(pos<count && priority(queue[pos].id)>=priority(id))++pos;
    if(pos==0)started=now;
    for(int j=count;j>pos;--j)queue[j]=queue[j-1];
    queue[pos]={id,now};
    ++count;
  }
  Notice tick(uint32_t now,float seconds,bool enabled) {
    if(!enabled)clear();
    uint32_t period=seconds>=5 && seconds<=30 ? uint32_t(seconds*1000.f) : 12000;
    if(count && now-started>=period)erase(0,now);
    while(count && now-queue[0].received>60000u)erase(0,now);
    return count?queue[0].id:None;
  }
  uint32_t elapsed(uint32_t now) const {return count?now-started:0;}
  static const char *label(int code) {
    static constexpr const char *labels[]={"Clock","Air out","Air OK","Wash done",
        "Welcome home","Washing","Dryer done","Door open","Air Check","Doorbell",
        "Preview","Alarm","Dance","Display off","Next alarm","Weather","Air Check","City preview","Flyover",
        "Knock calibration","Event preview"};
    return unsigned(code)<sizeof(labels)/sizeof(labels[0])?labels[code]:labels[0];
  }
};
inline Notices notices;
// Only the current request is held in RAM. HA validates the reading ages.
struct AirReadings {int ppm=-1,temp10=-1000,humidity=-1,limit=-1;};
inline AirReadings readings;
} // namespace crew
