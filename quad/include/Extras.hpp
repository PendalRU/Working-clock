#pragma once
#include "Panel.hpp"
#include "ExtraArt.hpp"
#include "PanoramaData.hpp"

// Street models sit on row 115. Call extra() over the city but before the
// clock digits and active crew. All coordinates here are logical LEDs.
namespace pixel::street {
constexpr float tau=6.28318530718f;
inline int px(float x){return int(lroundf(x));}
inline float unit(float u){return u>0.f?(u>=1.f?1.f:u):0.f;}
inline float ease(float u){u=unit(u);return u*u*(3.f-2.f*u);}

inline void stamp(Panel &p,unsigned pose,int left,int top) {
  using namespace extra_art;
  const uint16_t *src=refs+pose;
  const int height=*src++;
  for(int j=0;j<height;++j){
    const int y=top+j;
    if(unsigned(y)>=116)continue;
    const auto *line=pixels+2*src[j];
    const int x=left+line[0], count=std::min<int>(line[1],160-x);
    for(int i=std::max(0,-x);i<count;++i){
      auto slot=line[i+2];
      if(slot)p.pixels[y*160+x+i]=Panel::expand(ink[slot]);
    }
  }
}

inline void glow(Panel &p,int x,int y,int radius,uint32_t colour,float opacity){
  if(opacity<.001f)return;
  for(int j=-radius;j<=radius;++j)if(y+j<116){
    auto &row=panorama::glow[(std::abs(j)*33+radius/2)/radius];
    for(int i=-radius;i<=radius;++i){
      int a=row[(std::abs(i)*33+radius/2)/radius];
      if(a)p.tint(x+i,y+j,colour,a*(opacity/255));
    }
  }
}
inline void headlights(Panel &p,int x,int y,int dir){
  glow(p,x,y,6,0xffd450,.39f);
  for(int i=1;i<=10;++i)for(int j=-(i+6)/7;j<=i/4;++j)
    p.tint(x+dir*i,y+j,0xffeb86,.32f-.028f*i);
}

// Only the lamps, progress strip and boxes depend on external data. Hold the
// wheels still after arrival, while the beacons keep running independently.
inline void vehicles(Panel &p,uint32_t age,int service,int percent){
  const float arrival=ease(age/1950.f);
  if(percent>=0){
    int x=-61+px(80*arrival);
    int progress=std::min(percent,100);
    headlights(p,x+60,106,1);
    stamp(p,extra_art::truck[(x+95)%19],x,84);
    p.box(x+18,110,(progress+2)/4,2,0x77ffb6);
    for(int i=0;i<10&&progress>i*10;++i){
      int x0=x+36-i%5*8;
      int base=107-i/5*8;
      int fill=std::min(10,progress-10*i),size=(fill*8+5)/10;
      int top=base-size+1;
      p.box(x0,top,7,size,0xbf5a20);
      p.box(x0+1,top,5,size-1,0xffae43);
      p.box(x0+5,top,2,size-1,0xe5832a);
      if(size>2)p.box(x0+3,top,1,3,0xffe8a6);
      if(size>4)p.box(x0+1,base-1,2,1,0xab4322);
      if(fill==10){
        p.box(x0,base-7,7,1,0xffcf6a);
        p.box(x0+3,base-7,1,2,0xfff6ca);
      }
    }
  }
  if(service>0){
    int x=160-px(63*arrival);
    float pulse=.5f+.5f*sinf(tau*(age%1100)/1100);
    constexpr uint32_t lamps[]={0xfe233c,0x2772fc};
    headlights(p,x,106,-1);
    for(int j=0;j<2;++j)glow(p,x+39-j*20,90,8,lamps[j],.60f*(j?1-pulse:pulse));
    stamp(p,extra_art::van[(179-x)%19],x,84);
    for(int j=0;j<2;++j){
      const int lamp=x+39-j*20;
      const float level=j?1-pulse:pulse;
      p.box(lamp-1,90,3,2,Panel::blend(0x141e32,lamps[j],.45f+.55f*level));
      p.dot(lamp,90,Panel::blend(lamps[j],0xebffff,level));
    }
  }
}

inline void torches(Panel &p,float t){
  for(int k=0;k<3;++k){
    int x=int(nearbyintf(171+26*k-30*t));
    if(x<=-12||x>=191)continue;
    int cx=x-px(1.4f+.68f*sinf(3*t+k*.8f));
    for(int i=0;i<23;++i){
      int xx=cx-5-i;
      if(unsigned(xx)>=160)continue;
      float width=1+i*.17f;
      for(int y=103;y<116;++y){
        float power=.62f*(1-i/23.f)*(1-fabsf(y-(109+i*.2f))/width);
        if(power>0)p.tint(xx,y,0xffe67c,power);
      }
    }
  }
}

// Additive screen blending avoids any dark rectangle around spotlights and
// fireworks. A zero-intensity emitter always leaves the destination unchanged.
inline void light(Panel &p,int x,int y,uint32_t colour,float power){
  if(unsigned(x)>=160||unsigned(y)>=116||power<=0)return;
  const uint32_t back=p.at(x,y);
  const int strength=px(unit(power)*256);
  uint32_t out=0;
  for(int shift:{0,8,16}){
    int old=(back>>shift)&255;
    int add=((colour>>shift)&255)*strength*(255-old);
    out|=uint32_t(old+(add+32640)/65280)<<shift;
  }
  p.dot(x,y,out);
}
constexpr uint32_t beams[]={0x2decff,0xfb4595,0xf0a829,0x5e6cf6,0xbb57f3,0x41f5ab};
inline void spotlights(Panel &p,uint32_t age,float strength=-1.f){
  const float t=(age%5609987u)*.001f;
  const float fade=strength<0?ease(t)*ease((17-t)*.5f):strength;
  if(fade==0)return;
  const int beat=age/600;
  const float pulse=expf(-4.f*(age%600)/600);
  constexpr int posts[][2]={{19,86},{50,91},{77,97},{103,93},{139,82}};
  const int height=42+px(18*pulse);
  for(int k=0;k<5;++k){
    int x=posts[k][0],y=posts[k][1];
    uint32_t colour=Panel::blend(beams[k],beams[(beat+2*k)%6],pulse);
    float tilt=.44f*sinf(t*1.12f+k*1.14f)+(k<2?.18f:-.18f);
    for(int h=0;h<height;++h){
      float u=float(h)/height;
      float power=fade*(.71f+.29f*pulse)*(1-u*sqrtf(u));
      float middle=x+h*tilt;
      float width=2.5f+.142f*h;
      for(int xx=px(middle-width);xx<=px(middle+width);++xx){
        float side=unit(fabsf(xx-middle)/width);
        float level=h==0&&std::abs(xx-x)<=1?fade:power*(1-.85f*std::max(.2f,side));
        light(p,xx,y-h,colour,level);
      }
    }
  }
  if(!p.style.city||!p.style.lights)return;
  int k=0;
  for(const auto &pane:panorama::panes){
    float power=fade*(.1f+.65f*pulse)*(.60f+.40f*sinf(beat+(pane.x-16)*.15f));
    uint32_t colour=beams[(beat+k++/15)%6];
    for(int y=0;y<pane.h;++y)for(int x=0;x<pane.w;++x)
      light(p,pane.x+x,pane.y+y,colour,power);
  }
}

inline void fireworks(Panel &p,uint32_t age){
  // The ten bursts fit inside nine seconds including the last falling sparks.
  constexpr int centres[][2]={{51,55},{104,36},{19,47},{135,63},{78,29}};
  constexpr float tails[]={1.f,.898f,.790f,.676f,.553f,.416f};
  for(int n=0;n<10;++n){
    int dt=int(age)-680*n;
    if(dt<0||dt>=2860)continue;
    float t=dt*.001f;
    float x=centres[n%5][0]+3*sinf(3.f*n);
    int y=centres[n%5][1];
    for(int j=11;j>=0;--j){
      float q=t-j*.022f;
      if(q>=0&&q<1)light(p,px(x+(1-q)*(n%2?12:-8)),px(y+(103-y)*powf(1-q,1.8f)),
                        0xffd25c,1-j/12.f);
    }
    const float u=(t-1)/1.86f;
    if(u<0)continue;
    for(int k=0;k<26;++k){
      float angle=tau*k/26+n;
      float radius=(19+4*sinf(8*k+n))*(k%2?.62f:1.f);
      float dx=radius*cosf(angle),dy=radius*sinf(angle);
      float start=.45f+.14f*sinf(k),end=.92f+.08f*cosf(4*k);
      float strength=1-ease((u-start)/(end-start));
      if(strength<=0)continue;
      for(int j=5;j>=0;--j){
        float a=u-.024f*j;
        if(a<0)continue;
        float r=a*(2-a);
        int sy=px(y+r*dy+17*a*a);
        if(sy>=15&&sy<91)
          light(p,px(x+r*dx+5*a*a),sy,beams[(n+k%2)%6],strength*tails[j]);
      }
    }
    if(u<.12f){
      int r=px(2-14*u);
      for(int i=-r;i<=r;++i)for(int j=-r;j<=r;++j)
        if(i*i+j*j<=r*r+1)light(p,px(x)+i,y+j,0xfff6cf,1);
    }
  }
}
} // namespace pixel::street

namespace pixel {
inline void extra(Panel &p,int index,uint32_t ageMs,int service,int percent){
  if(index==0){street::vehicles(p,ageMs,service,percent);return;}
  if(index==8){if(ageMs<9000)street::fireworks(p,ageMs);return;}
  if(index<1||index>7)return;
  const uint32_t frame=extra_art::starts[index-1]+ageMs/50;
  if(frame>=extra_art::starts[index])return;
  const float t=(ageMs/50)*.05f;
  if(index==1){
    const int x=-39+street::px(101*street::ease(t/2.2f))+street::px(104*street::ease((t-21.9f)/2.1f));
    street::headlights(p,x+36,109,1);
  }else if(index==5)street::torches(p,t);
  else if(index==7)street::spotlights(p,ageMs);
  for(int k=extra_art::offsets[frame];k<extra_art::offsets[frame+1];++k){
    const auto &a=extra_art::actors[k];
    street::stamp(p,a.pose,a.x,a.y);
  }
}
} // namespace pixel
