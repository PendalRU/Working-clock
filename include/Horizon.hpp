#pragma once
#include <cmath>
#include <cstdint>
#include "Moon.hpp"

namespace crew {
// The horizon lies among the rooftops. At transit the centre of either
// disc reaches the middle bar of the clock, even on a short winter day.
struct Horizon {
  struct Body { float altitude=-90, azimuth=180, peak=24; };
  static constexpr int topRow=23, horizonRow=51;
  Body sun{}, moon{};
  bool valid=false;

  static Horizon at(int64_t utc,double lat,double lon) {
    if(!(fabs(lat)<=90 && fabs(lon)<=180))return {};
    constexpr double rad=0.017453292519943295;
    const double d=(double(utc)-946728000.)/86400.;
    const double phi=lat*rad, tilt=(23.4393-0.000000356*d)*rad;
    const double sidereal=(280.46061837+360.98564736629*d+lon)*rad;
    auto position=[&](double l,double b,double parallax) {
      double ra=atan2(sin(l)*cos(tilt)-tan(b)*sin(tilt),cos(l));
      double dec=asin(sin(b)*cos(tilt)+cos(b)*sin(tilt)*sin(l));
      double h=sidereal-ra;
      double alt=asin(sin(phi)*sin(dec)+cos(phi)*cos(dec)*cos(h));
      double az=atan2(sin(h),cos(h)*sin(phi)-tan(dec)*cos(phi));
      const double peak=90.-fabs((phi-dec)/rad);
      return Body{float(alt/rad-parallax*cos(alt)),float(180+az/rad),
                  float(peak-parallax*cos(peak*rad))};
    };
    double g=rad*(357.5291092+.98560028*d);
    double solar=rad*(280.46646+.98564736*d+1.9146*sin(g)+.02*sin(2*g));
    // The existing phase model already contains the leading lunar perturbations.
    double lunar=solar+moonPhase(utc)*6.283185307179586;
    double f=rad*(93.272095+13.22935024*d), m=rad*(134.963396+13.064993*d);
    double e=rad*(297.850192+12.19074912*d);
    double b=rad*(5.128*sin(f)+.28*sin(m+f)+.277*sin(m-f)+.173*sin(2*e-f));
    return {position(solar,0,0),position(lunar,b,.95+.05*cos(m)),true};
  }
  static int column(float azimuth) {
    return 3+int(lroundf(57*fminf(1,fmaxf(0,(azimuth-42)/276))));
  }
  static int row(Body body) {
    float u=fminf(1.f,fmaxf(0.f,body.altitude/fmaxf(1.f,body.peak)));
    return horizonRow-int(lroundf((horizonRow-topRow)*u));
  }
  // Fill behind the foreground, before compositing translucent clouds.
  template<class Surface> void glow(Surface& c) const {
    if(!valid)return;
    const float h=sun.altitude;
    const float day=fminf(1,fmaxf(0,(h+6)/18));
    const float amber=fmaxf(0,1-fabsf(h-1)/8);
    int sx=column(sun.azimuth);
    for(int y=37;y<60;++y){
      float t=fminf(1,(y-36)/18.f);
      uint32_t base=Surface::blend(0,Surface::blend(0x040829,0x195489,day),t);
      for(int x=0;x<64;++x) {
        if(c.pixels[y*64+x])continue;
        float glow=amber*fminf(1,t*1.65f)*(.18f+.82f*fmaxf(0,1-abs(x-sx)/41.f));
        c.dot(x,y,Surface::blend(base,sun.azimuth<180?0xf27c4c:0xed4751,glow));
      }
    }
  }
  template<class Surface> void draw(Surface& c,float phase) const {
    if(!valid)return;
    const float h=sun.altitude,day=fminf(1,fmaxf(0,(h+6)/18));
    int sx=column(sun.azimuth);
    auto disk=[&](Body body,bool solar){
      if(body.altitude<-.83f)return;
      int cx=column(body.azimuth);
      int cy=row(body);
      for(int j=-3;j<=3;++j)for(int i=-3;i<=3;++i) {
        uint32_t color=0;
        if(solar){
          int r=i*i+j*j;
          if(r<=10)color=Surface::blend(0xff7121,0xfff486,(r>6?.29f:.78f)-.042f*j+.1f*day);
        }else {
          color=moonPixel(phase,i+3,j+3);
          if(color&&day>.55f)color=Surface::blend(color,0x4085bf,.32f);
        }
        if(color && !c.pixels[(cy+j)*64+cx+i])c.dot(cx+i,cy+j,color);
      }
    };
    if(h<-.83f || abs(sx-column(moon.azimuth))>=7 || abs(row(sun)-row(moon))>=7)
      disk(moon,false);
    disk(sun,true);
  }
};
} // namespace crew
