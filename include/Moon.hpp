#pragma once
#include <math.h>
#include <stdint.h>

namespace crew {
// Approximate geocentric difference in ecliptic longitude in turns.
// Use UTC directly, independent of the displayed time zone and DST.
// Evaluate at most once per minute. Reduce each large angle before
// converting to single precision for the ESP32's periodic corrections.
inline float moonPhase(int64_t utcSeconds) {
  const double days=(double(utcSeconds)-946728000.0)/86400.0; // J2000 noon
  const auto wrap=[](double degrees) {
    return float(degrees-360.0*floor(degrees/360.0));
  };
  constexpr float radians=0.01745329252f;
  const float mean=wrap(297.8501921+12.19074912*days);
  const float d=mean*radians;
  const float m=wrap(357.5291092+0.98560028*days)*radians;  // solar anomaly
  const float l=wrap(134.9633964+13.06499295*days)*radians; // lunar anomaly
  const float f=wrap(93.2720950+13.22935024*days)*radians;  // latitude argument
  // Leading lunar longitude terms and the solar equation of center.
  const float corr=6.289f*sinf(l)+1.274f*sinf(2*d-l)+.658f*sinf(2*d)
    +.214f*sinf(2*l)-.186f*sinf(m)-.114f*sinf(2*f)+.059f*sinf(2*d-2*l)
    +.057f*sinf(2*d-m-l)+.053f*sinf(2*d+l)+.046f*sinf(2*d-m)
    +.041f*sinf(l-m)-.035f*sinf(d)-.031f*sinf(l+m)
    -1.915f*sinf(m)-.020f*sinf(2*m);
  const float turn=(mean+corr)/360.f;
  return turn-floorf(turn);
}

// A 7×7 disk with a thin blue earthshine rim. In this northern view waxing lights
// the right limb, waning the left. Negative phase means no valid time.
inline uint32_t moonPixel(float phase,int x,int y) {
  if(!(phase>=0.f && phase<=1.f) || unsigned(x)>6 || unsigned(y)>6)return 0;
  static constexpr int radius[]={1,2,3,3,3,2,1};
  const int radiusX=radius[y], offset=x-3;
  if(offset < -radiusX || offset > radiusX)return 0;
  const bool rim=offset==-radiusX || offset==radiusX || y==0 || y==6;
  const int limb=radiusX+(phase>.5f?offset:-offset);
  const float age=phase>.5f?1.f-phase:phase;
  // Project the terminator onto each row and shade its fractional pixel.
  // Lift the outermost sliver early enough to see a day-old crescent.
  const float lit=.5f-.5f*cosf(age*6.283185307f);
  float cover=lit*(2*radiusX+1)-limb;
  if(limb==0)cover=fmaxf(cover,fminf(.65f,20.f*(age-.012f)));
  const int light=int(fminf(1.f,fmaxf(0.f,cover))*256+.5f);
  const uint32_t dark=rim?0x426b86:0x182d42;
  constexpr uint32_t bright=0xc4edff;
  auto channel=[&](int shift) {
    int a=(dark>>shift)&255, b=(bright>>shift)&255;
    return uint32_t(a+((b-a)*light)/256)<<shift;
  };
  return channel(16)|channel(8)|channel(0);
}
} // namespace crew
