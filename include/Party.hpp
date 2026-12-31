#pragma once
#include "Crew64.hpp"

namespace crew {
namespace party {
// Illumination in the sky always stays behind the existing artwork. The
// dancers, on the other hand, stand in front of the buildings on the street.
inline void skyPixel(Canvas& c, int x, int y, Ink ink) {
  if(unsigned(x)>=64 || y<11 || y>=floorY) return;
  auto& pixel=c.pixels[y*64+x];
  if(!pixel) pixel=ink;
}

// Screen blending adds colored light without darkening any underlying
// channel. A beam with zero coverage reproduces the exact original pixel.
inline Ink illuminate(Ink bg, Ink color, float coverage) {
  const Ink light=shade(color,int(coverage*256.f+.5f));
  if(!bg || !light)return bg|light;
  Ink out=0;
  for(unsigned shift:{0u,8u,16u}){
    unsigned a=(bg>>shift)&255, b=(light>>shift)&255;
    out|=(a+((255-a)*b+127)/255)<<shift;
  }
  return out;
}

template<class DrawSky>
inline void lights(Canvas& c, uint32_t ms, float beat, float fade, unsigned serial,
                   DrawSky&& background) {
  // At this point only numbers and the colon occupy rows 10..36. Preserve
  // their silhouette separately so weather and overlapping beams can mix.
  uint32_t face[64]{};
  if(fade>0)for(int y=digitTop;y<cityTop;++y)for(int x=0;x<64;++x)
    if(c.pixels[64*y+x])face[x]|=1u<<(y-digitTop);
  background(c);
  constexpr Ink colors[]={0x26efec,0xff51ab,0xffb52c,0x5987ff,0xb374ff,0x53ffab};
  constexpr int sources[]={3,14,30,49,60};
  float pulse=fminf(1.f,fmaxf(0.f,beat));
  fade=fminf(1.f,fmaxf(0.f,fade));
  if(fade<=0)return;
  // Keep the core above the first visible CIE slot at 0.1% brightness.
  // Feather both edges and use the same resting color between counts.
  unsigned lead=serial%5;
  for(unsigned i=0;i<5;++i) {
    int x0=sources[i], y0=floorY-skylineHeights[x0/4];
    int direction=i<2?1:i>2?-1:(serial&1)?1:-1;
    float sway=sinf(float((ms*(5u+i)+i*15381u)&65535u)*.000095874f);
    unsigned pattern=(serial+i)%4;
    float tilt=pattern==0?.58f:pattern==1?.17f:pattern==2?-.22f:.36f;
    float slope=.20f*sway+direction*tilt*pulse;
    float power=pulse*(i==lead?1.f:.82f);
    float tall=14.f+14.f*power;
    float gain=(.59f+.41f*power)*fade;
    Ink color=Canvas::blend(colors[i],colors[(serial+i*2)%6],pulse);
    for(int h=0;h<tall;++h) {
      int y=y0-h;
      float center=x0+slope*h, radius=1.6f+.13f*h;
      float v=h/tall, level=gain*(1.f-v*v);
      if(y<cityTop)level*=.77f;
      for(int x=int(ceilf(center-radius));x<=int(center+radius);++x) {
        if(unsigned(x)>=64 || (y<cityTop && (face[x]&(1u<<(y-digitTop)))))continue;
        float u=fabsf(x-center)/radius;
        if(u>=1.f)continue;
        auto& dst=c.pixels[64*y+x];
        dst=illuminate(dst,color,level*(1.f-ease(u)));
      }
    }
  }
  // Light windows across the street in a travelling wave.
  for(int b=0;b<16;++b) {
    int top=floorY+1-skylineHeights[b];
    unsigned phase=(unsigned(b)+16-(serial*3)%16)%16;
    float depth=phase<4?.92f:phase<8?.61f:.4f;
    auto color=Canvas::blend(colors[(b/3)%6],colors[(serial+unsigned(b/3))%6],pulse);
    for(int j=top+1;j<floorY;j+=3) {
      Ink& pixel=c.pixels[64*j+windowX(b,j)];
      pixel=illuminate(pixel,color,fade*(.07f+pulse*depth));
    }
  }
}

inline void lights(Canvas& c, uint32_t ms, float beat, float fade, unsigned serial=0) {
  lights(c,ms,beat,fade,serial,[](Canvas&){});
}

// Two mirrored side steps, two kicks, a wave and a group hop on eight.
// Everyone returns to the same neutral stance at the end of each count.
inline void dancer(Canvas& c, int center, int who, float lift, unsigned serial) {
  float pulse=fminf(1.f,fmaxf(0.f,lift));
  int face=who<2?1:-1;
  int pose=serial%8;
  bool jump=pose==7;
  bool kick=pose==2 || pose==3;
  int side=((serial+(serial>>3))&1u)?face:-face;
  int x=center+(jump?0:side*int(lroundf(pulse)));
  int feet=floorY-(jump?int(lroundf(2.4f*pulse)):0);
  // Erase only the standard boots and forearms to make room for the pose.
  Ink under[5][7]{};
  for(int j=0;j<5;++j) for(int i=0;i<7;++i) {
    int col=x-3+i;
    if(unsigned(col)<64)under[j][i]=c.pixels[(feet-4+j)*64+col];
  }
  c.worker(x,feet,face,0,false,false);
  for(int j=0;j<5;++j) for(int i=0;i<7;++i)
    if(i==0 || i==6 || j>=3) c.dot(x-3+i,feet-4+j,under[j][i]);
  for(int s:{-1,1}) {
    int dx=1,lift=0;
    if(kick && s==side) {
      dx+=int(lroundf(2*pulse));
      lift=dx-1;
    } else if(jump && pulse>.38f) {
      dx=2;
      lift=s==side?1:0;
    } else if(!jump && s==-side && pulse>.42f)lift=1;
    c.box(x+(s>0?1:-dx),feet-2,dx,1,0x2189ed);
    if(!lift)c.dot(x+s*dx,feet-1,0x2189ed);
    c.box(x+s*dx-(s<0),feet-lift,2,1,0x92adbf);
    bool up=jump || pose==6 || s==(kick?-side:side);
    int raise=-1+int(lroundf(pulse*(up?6.f:pose==2?1.f:2.f)));
    int elbow=feet-4, hand=elbow-raise;
    int reach=pulse>.24f?4:3;
    c.dot(x+s*3,elbow,0xff6824);
    c.box(x+s*reach,raise>0?hand:elbow,1,1+abs(raise),0xff6824);
    c.dot(x+s*reach,hand,0xfff1d6);
    if(raise>=3)c.dot(x+s*(reach+1),hand,0xffd5a5);
  }
}

// A different launch position, color pair, height and spread for every shell.
// The trajectory depends on elapsed time, not an accumulating particle buffer.
inline uint32_t seedFor(uint32_t n) {
  uint32_t z=(n+1)*0x9e3779b9u;
  z=(z^(z>>16))*0x7feb352du;
  return z^(z>>15);
}
inline void shell(Canvas& c,uint32_t n,int age) {
  static constexpr Ink colors[][2]={
    {0xff638e,0xffba70},{0x54d6ff,0x998fff},{0xf89d39,0xffed9b},
    {0x69edb1,0x6cc9ff},{0xba71ef,0xff90b1},{0xf85674,0xffcf54}
  };
  static constexpr int8_t rays[16][2]={
    {64,0},{59,24},{45,45},{24,59},{0,64},{-24,59},{-45,45},{-59,24},
    {-64,0},{-59,-24},{-45,-45},{-24,-59},{0,-64},{24,-59},{45,-45},{59,-24}
  };
  const uint32_t seed=seedFor(n);
  constexpr int lanes[]={7,41,22,56};
  int x=lanes[n%4]+int(seed%3)-1;
  int y=((seed&16u)?offY[1]:offY[2])-1+int((seed>>5)%3);
  int dx=6+int((seed>>11)%8);
  if(x>32)dx=-dx;
  int climb=850+int((seed>>7)%220);
  int duration=1970+int((seed>>18)%450);
  int ageBurst=age-climb;
  if(ageBurst>=duration) return;
  const Ink* palette=colors[(n+seedFor(n/6)%3*2)%6];
  if(ageBurst<240) {
    // The rocket slows near its apex, leaving a short, gold ember trail.
    for(int i=0;i<8;++i) {
      int elapsed=age-i*34;
      if(elapsed<0 || elapsed>=climb) continue;
      float u=float(elapsed)/climb;
      int px=x+int(lroundf(dx*(1-u)));
      int py=mix(floorY-10,y,u*(1.68f-.68f*u));
      skyPixel(c,px,py,shade(i?palette[1]:0xffde90,240-29*i));
    }
  }
  if(ageBurst<0) return;
  float ageRatio=float(ageBurst)/duration;
  bool willow=seed%3==0;
  float gravity=willow?17.f:9.f;
  float wind=(seed&1)?2.f:-2.f;
  int radius=10+int((seed>>15)%5);
  // Long points on alternating rays surround a shorter, contrasting crown.
  for(int i=0;i<16;++i) {
    int inner=(i+int(n&1))&1;
    float size=inner?.68f:1.f;
    float vx=rays[i][0]*(size*radius/64.f);
    float vy=rays[i][1]*(size*radius/64.f);
    float endAt=.82f+float((seed>>(i%13))&7)*.025f;
    float brightness=1.f-ease(progress(int(ageRatio*1000),int((endAt-.41f)*1000),int(endAt*1000)));
    if(brightness<=0)continue;
    int trail=willow?6:4;
    for(int k=0;k<trail;++k) {
      float u=ageRatio-k*.059f;
      if(u<0.f)break;
      float spread=u*(2.f-u);
      int px=x+int(lroundf(vx*spread+wind*u*u));
      int py=y+int(lroundf(vy*spread+gravity*u*u));
      int gain=int(brightness*(256-(willow?37:52)*k));
      skyPixel(c,px,py,shade(palette[inner],gain));
    }
  }
}
} // namespace party

inline void drawFireworks(Canvas& canvas,uint32_t nowMs) {
  constexpr uint32_t gap=890;
  uint32_t current=nowMs/gap;
  for(uint32_t i=0;i<4 && i<=current;++i)
    party::shell(canvas,current-i,int(nowMs%gap+i*gap));
}
} // namespace crew
