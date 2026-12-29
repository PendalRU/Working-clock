#pragma once
#include <stdint.h>
#include <math.h>

namespace crew {
// HA refreshes the same small playback lease for any recognized track.
// Both legacy playback values have identical behavior on this clock.
struct Music {
  bool playing=false;
  uint32_t updated=0;
  void receive(int value,uint32_t now) {
    playing=value==1 || value==2;
    updated=now;
  }
  void update(uint32_t now,bool online) {
    if(!online || now-updated>=12000)playing=false;
  }
};
inline Music music;

// A smooth 100 BPM step, with zero speed at the start and end. The
// choreography advances with elapsed time even if a frame was skipped.
struct Rhythm {
  static constexpr unsigned period=600;
  unsigned count;
  float lift;
  explicit Rhythm(uint32_t t, unsigned delay=0) {
    const uint32_t age=t<delay?0:t-delay;
    count=age/period;
    lift=.5f-.5f*cosf(float(age%period)*(6.283185307f/period));
  }
};
} // namespace crew
