#pragma once
#include "WeatherFeed.hpp"

namespace crew {
namespace sky {
// Looking south, east is left, just as for aircraft. A wind bearing is
// the direction the wind comes FROM, measured clockwise from north.
inline float kmh(float speed, std::string_view unit) {
  if (!isfinite(speed) || speed < 0.f) return 0.f;
  if (unit == "m/s") return speed * 3.6f;
  if (unit == "mph") return speed * 1.609344f;
  if (unit == "kn" || unit == "kt") return speed * 1.852f;
  return unit == "km/h" ? speed : 0.f;
}

inline float cloudCover(std::string_view state,float measured) {
  if (state.empty() || state=="unavailable" || state=="unknown") return 0;
  if (measured >= 0 && measured <= 100) return measured;
  if (state=="partlycloudy" || state=="windy-variant") return 40;
  if (state=="cloudy" || fromCondition(state)!=Weather::Clear) return 85;
  return 0;
}

// Capture the original foreground once. Terrain, digits, workers and drops are
// protected, while any number of translucent layers can share the sky.
struct Layer {
  Canvas &canvas;
  static constexpr int top=11,bottom=48;
  uint64_t occupied[bottom-top+1]{};
  explicit Layer(Canvas& c):canvas(c){
    for(int y=top;y<=bottom;++y){
      uint64_t row=0;
      for(int x=0;x<64;++x)if(c.pixels[y*64+x])row|=uint64_t(1)<<x;
      occupied[y-top]=row;
    }
  }
  bool open(int x,int y)const{
    return unsigned(x)<64&&unsigned(y-top)<=unsigned(bottom-top)
        && !(occupied[y-top]&(uint64_t(1)<<x));
  }
  // Both source samples have their own coverage. A transparent sample leaves
  // the existing backdrop intact, including a cloud at a different depth.
  void span(int x,int y,Ink left,Ink right,int frac,int opacity) {
    if((!left&&!right)||!open(x,y))return;
    int a=left?(frac*opacity+128)>>8:0;
    int b=right?opacity-((frac*opacity+128)>>8):0;
    if(!a&&!b)return;
    auto& dst=canvas.pixels[y*64+x];
    Ink color=0;
    for(int s:{0,8,16}){
      unsigned v=((dst>>s)&255)*(256-a-b)+((left>>s)&255)*a+((right>>s)&255)*b;
      color|=((v+128)>>8)<<s;
    }
    dst=color;
  }
};

struct CloudBank {
  // Subpixel travel accumulates between measurements. Changing the wind
  // adjusts velocity instead of teleporting the clouds to a new position.
  float travel=0, velocity=0, cover=0;
  uint32_t last=0;
  bool ready=false;
  static float target(float speed,float bearing) {
    if (!(speed>0)) return 0;
    float east = isfinite(bearing) && bearing>=0 && bearing<=360
        ? -sinf(bearing*.01745329252f) : 1.f;
    // At right angles to the screen show a slow sideways drift.
    float direction = east < -.08f ? 1.f : -1.f;
    return fminf(4.5f,speed*.08f)*direction*(.28f+.72f*fabsf(east));
  }
  void advance(uint32_t now,float speed,float bearing,float amount,bool animated) {
    float goal = target(speed,bearing);
    if (!ready) {
      velocity=goal;
      cover=amount;
      ready=true;
      last=now;
    }
    const float dt=fminf(.25f,(now-last)*.001f);
    last=now;
    if (!animated) { cover=amount; return; }
    velocity+=(goal-velocity)*dt*.9f;
    cover+=(amount-cover)*dt*.55f;
    travel+=velocity*dt;
    // Ratios of 1/4 keep all layers seamless at both wrap boundaries.
    if (travel>=256.f) travel-=256.f;
    if (travel<0) travel+=256.f;
  }
  // Two independently lit banks of pixel clouds, defined by column heights.
  // Interpolate the sky horizontally only. Bright pixels already belong to
  // the clock face, city, crew or precipitation and must survive unchanged.
  static Ink sample(const uint8_t* shape,int w,int x,int y,bool distant) {
    if (x<0 || x>=w || y>=shape[x]) return 0;
    if (distant) return y==shape[x]-1 ? 0x344c6b : 0x22334b;
    if (y==shape[x]-1 && y>0) return 0x628ab1;
    return y>=2?0x476790:y==1?0x364f77:0x263e62;
  }
  void puff(Layer& layer, int anchor, int base, float speed, float threshold,
            float brightness, unsigned variant) const {
    float level=fminf(1.f,(cover-threshold)/15.f);
    if (!(level>0)) return;
    static constexpr uint8_t shapes[][16]={
      {1,2,3,3,2,3,5,6,6,5,3,3,4,3,2,1},
      {1,2,2,3,4,4,3,2,3,2,1,1},
      {1,1,2,2,3,3,2,2,1}
    };
    constexpr int width[]={16,12,9};
    constexpr int height[]={6,4,3};
    const int w=width[variant];
    const uint8_t* shape=shapes[variant];
    float pos=anchor+travel*speed;
    int x0=int(floorf(pos));
    const int right=int((pos-x0)*256);
    int gain=int(brightness*level*256);
    for(int y=0;y<height[variant];++y) {
      Ink previous=0;
      for(int i=0;i<=w;++i) {
        Ink here=sample(shape,w,i,y,variant==2);
        layer.span(wrap(x0+i),base-y,previous,here,right,gain);
        previous=here;
      }
    }
  }
  void draw(Layer& c, Weather condition) const {
    if(cover<1) return;
    const float gain=condition==Weather::Clear?1.f:.64f;
    puff(c,50,21,.25f,88.f,gain*.56f,2);
    puff(c, 2,33,.5f,68.f,gain*.62f,2);
    puff(c,26,13,.5f,41.f,gain*.86f,2);
    puff(c,42,43,.75f,22.f,gain*.94f,1);
    puff(c,31,47,1.f,80.f,gain*.81f,0);
    puff(c, 9,45,1.f, 4.f, gain,0);
    puff(c,56,47,1.25f,54.f,gain*.80f,1);
  }
  void draw(Canvas& c, Weather condition) const {
    Layer layer(c);
    draw(layer,condition);
  }
};
inline CloudBank clouds;
} // namespace sky
} // namespace crew
