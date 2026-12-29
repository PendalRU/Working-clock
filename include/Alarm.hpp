#pragma once
#include <stdint.h>
#include <math.h>

namespace crew {
struct Alarm {
  enum Phase : uint8_t { Idle, Ring, Snooze };
  Phase phase=Idle;
  uint32_t started=0;
  bool single=false;
  unsigned route=0;  // 0 is the board, 1..4 are the allowed Cast destinations.
  static constexpr uint32_t duration=300000, delayMs=540000;
  static bool due(int repeat,int dow) {
    return repeat==0 || repeat==1 || (repeat==2 && dow>=1 && dow<=5)
        || (repeat==3 && (dow==0 || dow==6));
  }
  static const char *destination(unsigned index) {
    constexpr const char *names[]={"Idle","Speaker 1","Speaker 2","Speaker 3","Speaker 4"};
    return names[index<=4 ? index:0];
  }
  const char *status(bool enabled,bool valid) const {
    if(!enabled)return "Off";
    if(phase==Ring)return "Ringing";
    if(phase==Snooze)return "Snoozed";
    return valid?"Armed":"Waiting for time";
  }
  bool stop() {
    bool disable=phase!=Idle && single;
    phase=Idle;
    return disable;
  }
  void snooze(uint32_t ms) {
    if(phase==Ring) { phase=Snooze;started=ms; }
  }
  // Returns true only when the one-shot switch should switch itself off.
  bool tick(uint32_t ms,bool enabled,bool valid,uint32_t day,int dow,
            int minute,int scheduled,int repeat,unsigned target,uint32_t& last) {
    if(!enabled){phase=Idle;return false;}
    if(phase==Ring && ms-started>=duration)return stop();
    if(phase==Snooze && ms-started>=delayMs){phase=Ring;started=ms;}
    if(phase!=Idle || !valid || scheduled!=minute || !due(repeat,dow))return false;
    // Local date and minute protect against repeated frames and the autumn DST hour.
    uint32_t key=day*1440u+uint32_t(minute)+1;
    if(last==key)return false;
    last=key;
    route=target;
    single=repeat==0;
    phase=Ring;
    started=ms;
    return false;
  }
};
inline Alarm wake;
inline bool newYear(bool enabled,bool valid,int month,int day,int hour,int minute){
  return enabled && valid && month==1 && day==1 && hour==0 && minute>=0 && minute<10;
}

// Two short pulses of a single 800 Hz tone. A soft attack avoids an abrupt
// speaker transient. Output 16-bit mono at 16 kHz, shared with the Cast file.
inline int16_t alertSample(uint32_t n,float level) {
  constexpr int16_t wave[20]={0,3090,5878,8090,9511,10000,9511,8090,5878,3090,
                            0,-3090,-5878,-8090,-9511,-10000,-9511,-8090,-5878,-3090};
  uint32_t time=n%25600;
  if(time<3200 || time>=15680)return 0;
  time-=3200;
  uint32_t p=time%6720;
  if(p>=4800)return 0;
  float ramp=fminf(1.f,p/400.f)*fminf(1.f,(4800-p)/1200.f);
  return int16_t(wave[n%20]*ramp*level);
}
} // namespace crew
