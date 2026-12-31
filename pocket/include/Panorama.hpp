#pragma once
#include "Panel.hpp"
#include "PanoramaData.hpp"
#include "CloudDeck.hpp"
#if defined(CONFIG_IDF_TARGET_ESP32) || defined(POCKET_TEST_FAST)
#include <type_traits>
#endif

// The central 128 columns use the original quad128 art at native resolution.
// Viewport (x+16, y-8) leaves room for two extra buildings on either side.
namespace pixel::panorama {
constexpr float tau=6.28318530718f;
inline float unit(float f) {return f>0 ? (f<1 ? f : 1.f) : 0.f;}
inline float ease(float f) {f=unit(f);return f*f*(3-2*f);}
inline uint32_t mix(const uint32_t (&row)[3],float day,float warm){
  return Panel::blend(Panel::blend(row[0],row[1],day),row[2],warm);
}

template<class Surface> inline void halo(Surface &p,int x,int y,int r,uint32_t colour,float opacity) {
  const float scale=opacity/255.f;
  for(int j=-r;j<=r;++j){
    const auto &line=glow[(std::abs(j)*33+r/2)/r];
    for(int i=-r;i<=r;++i){
      const auto a=line[(std::abs(i)*33+r/2)/r];
      if(a)p.tint(x+i,y+j,colour,a*scale);
    }
  }
}

struct Position {
  int x=0,y=0;
  bool visible=false;
  Position(float altitude,float azimuth,float peak){
    if(!std::isfinite(altitude)||!std::isfinite(azimuth)||altitude<-.83f)return;
    visible=true;
    x=8+int(143*unit((azimuth-42)/276.f)+.5f);
    y=94-int(48*unit(altitude/(peak>=1.f ? peak : 45.f))+.5f);
  }
};

inline void orb(Panel &p,Position pos,bool solar,float phase,float veil=0){
  const int cx=pos.x,cy=pos.y;
  const float dx=solar ? 0.f : sinf(tau*phase),dz=solar ? 0.f : cosf(tau*phase);
  if(solar){
    halo(p,cx,cy,33,0xffa034,.62f*(1-.89f*veil));
    halo(p,cx,cy,17,0xffce40,.8f*(1-.77f*veil));
  }else halo(p,cx,cy,18,0x5eacff,(.17f+.23f*(1-dz))*(1-.6f*veil));
  for(int v=-8;v<=8;++v)for(int u=-8;u<=8;++u){
    int r=u*u+v*v;
    if(r>(solar ? 64 : 58))continue;
    uint32_t c;
    if(solar){
      c=Panel::blend(0xffffb1,0xff9123,.17f+v*.046f+r*.006f);
      if(r>55)c=Panel::blend(c,0xff8b1c,.53f);
    }else{
      auto island=[&](int a,int b,int z){return (u-a)*(u-a)+(v-b)*(v-b)<=z;};
      bool crater=island(-3,-3,3)||island(3,-2,3)||island(-1,4,2)||
                  island(-2,3,2)||island(4,2,1);
      uint32_t light=Panel::blend(0xeffbff,0x88c9f6,r/95.f+.28f*crater);
      uint32_t dark=Panel::blend(0x2e477d,0x151e3d,r/76.f+.35f*crater);
      c=Panel::blend(dark,light,.5f+1.1f*(dx*u-dz*sqrtf(58.5225f-r)));
    }
    if(solar)c=Panel::blend(c,0xffe6a3,.60f*veil);
    p.tint(cx+u,cy+v,c,1-.18f*veil);
  }
}

// Track displacement between samples, so new wind readings change the speed
// smoothly without jumping. The fractional position blends adjacent edge samples.
struct Air {
  uint32_t last=0;
  float offset[10]{};
  float speed=0,cover=0;
  bool ready=false;
  void advance(uint32_t now,float kmh,float bearing,float amount){
    const float target=std::clamp(.10f*cityWind(kmh,bearing),-6.f,6.f);
    if(!ready||!now){last=now;speed=target;cover=amount;ready=true;}
    float dt=std::min(.25f,(now-last)*.001f);
    last=now;
    speed+=(target-speed)*dt*.9f;
    cover+=(amount-cover)*dt*.55f;
    constexpr float rate[]={.65f,.71f,.85f,1.04f,.63f,.86f,1.17f,1.2f,1.55f,1.43f};
    for(int k=0;k<10;++k){
      offset[k]+=dt*speed*rate[k];
      if(offset[k]>=224)offset[k]-=224;
      if(offset[k]<0)offset[k]+=224;
    }
  }
  void render(Panel &p,float day,float warm,float weight=1) const {
    constexpr int start[][2]={{27,50},{93,64},{-30,66},{61,52},{131,31},
                              {57,26},{18,64},{109,47},{48,70},{161,71}};
    const uint32_t rim=mix(shades[10],day,warm);
    for(int k=0;k<10;++k){
      const int y=start[k][1];
      const float strength=unit(cover*10-k)*(y>57?.51f:.32f)*weight;
      if(strength<.001f)continue;
      int x=start[k][0]+int(offset[k]);
      if(x>=166)x-=224;
      if(x>=160)continue;
      const float fraction=offset[k]-int(offset[k]);
      for(int j=4;j<16;++j){
        uint64_t shape=puff[k][j];
        if(!shape)continue;
        uint64_t edge=j==13?rims[k]:0;
        const uint32_t body=j>=14 ? rim : mix(shades[j-4],day,warm);
        const float opacity=strength*((j>=14?154.f:224.f)/255);
        // Composite the two samples over the actual sky independently. This
        // preserves transparency when the sun or a second cloud passes behind.
        bool prev=false;
        uint32_t prior=body;
        for(int i=x;(shape||prev)&&i<160;++i,shape>>=1,edge>>=1){
          bool here=shape&1;
          uint32_t ink=(edge&1)?rim:body;
          if(i>=0&&(here||prev)){
            const float a=here?(prev?1.f:1.f-fraction):fraction;
            uint32_t colour=here ? (prev&&prior!=ink ? Panel::blend(ink,prior,fraction):ink) : prior;
            p.tint(i,y+j,colour,opacity*a);
          }
          prev=here;prior=ink;
        }
      }
    }
  }
};

template<class Surface> inline void foliage(Surface &p,uint32_t ms,int season,float wind){
  if(season!=1&&season!=3)return;
  constexpr uint32_t petals[]={0xffc4d8,0xfff3e0,0xfa8196};
  constexpr uint32_t copper[]={0xff8541,0xffd45c,0xd35727};
  const auto *pal=season==1 ? petals : copper;
  const float t=(ms%110000u)*.001f;
  for(int j=0;j<24;++j){
    const Leaf &v=leaves[j];
    float q=uint16_t(v.offset+uint32_t(uint64_t(ms)*v.speed/1000))/65536.f;
    int x=(j%2?42:107)+v.dx+int(lroundf(wind*q*3+sinf(q*tau+j)*3));
    int y=97+int(18*q+(v.dy/16.f)*(1-q)+.5f);
    p.dot(x,y,pal[j%3]);
    if(cosf(t*4+j)>.5f)p.dot(x+1,y-1,pal[(j+1)%3]);
  }
}

template<class Surface> inline void district(Surface &p,uint32_t ms,float day,int month,float wind){
#if defined(CONFIG_IDF_TARGET_ESP32) || defined(POCKET_TEST_FAST)
  // The opaque Pocket background uses the same palette for every row.
  // Leave the displaced district and translucent layers on the dot path.
  uint16_t rgb565[sizeof(colours)/sizeof(colours[0])];
  if constexpr(std::is_same_v<Surface,Panel>){
    if(p.opacity>=1.f)for(unsigned i=1;i<sizeof(rgb565)/sizeof(rgb565[0]);++i)
      rgb565[i]=Panel::pack(Panel::blend(colours[i].night,colours[i].day,day));
  }
#endif
  auto paint=[&](const uint8_t *src,int begin,int length){
#if defined(CONFIG_IDF_TARGET_ESP32) || defined(POCKET_TEST_FAST)
    if constexpr(std::is_same_v<Surface,Panel>){
      if(p.opacity>=1.f){
        auto *dst=p.pixels+begin;
        for(int x=0;x<length;++x)if(src[x])dst[x]=rgb565[src[x]];
        return;
      }
    }
#endif
    for(int x=0;x<length;++x)if(src[x]){
      Pair c=colours[src[x]];
      p.dot((begin+x)%160,(begin+x)/160,Panel::blend(c.night,c.day,day));
    }
  };
  for(int j=0;j<38;++j)paint(facades[j],(78+j)*160,160);
  const uint32_t cycle=ms%36000;
  if(p.style.lights)for(const Pane &w:panes){
    int k=(cycle+w.offset)%36000;
    if(k>=9000)continue;
    float a=ease(std::min(k,9000-k)*.001f)*(1-day*.86f);
    p.box(w.x,w.y,w.w,w.h,Panel::blend(p.at(w.x,w.y),w.lit,a));
  }
  const int season=(month>=1&&month<=12)?month%12/3:2;
  for(int j=0;j<20;++j)paint(groves[season*20+j],(96+j)*160+18,120);
  foliage(p,ms,season,wind);
  if(!p.style.lights)return;
  float beacon=unit(sinf((ms%2026834)*.0031f));
  beacon=beacon*beacon*beacon;
  p.dot(67,78,Panel::blend(0x6d374d,0xff5f3a,beacon*beacon));
  for(int x:{20,83,135}){
    if(day<.8f)halo(p,x,104,7,0xfe9a41,.39f*(1-day));
    p.dot(x,104,day<.8f?0xffea9c:0xc3a574);
  }
}
} // namespace pixel::panorama

namespace pixel {
inline void cityscape(Panel &p,uint32_t ms,float sunAlt,float sunAz,float moonAlt,float moonAz,
                      float phase,bool clouds,float windKmh,float windBearing,float coverPct,
                      int month,float sunPeak=45.f,float moonPeak=45.f,float darkSky=0.f,
                      bool storm=false,ExtraSky header={}){
  using namespace panorama;
  static Air air;
  static cloud::Thunder thunder;
  storm=storm&&clouds;
  air.advance(ms,windKmh,windBearing,unit(coverPct*.01f));
  const float deck=clouds?ease((air.cover-.39f)/.56f):0.f;
  const float veil=storm?std::max(.94f,deck):deck;
  const float day=ease((sunAlt+8)/22);
  const float warm=ease(1-fabsf(sunAlt-1)/8);
  // On the dim LED wall a night gradient can collapse into bright bands.
  // Flatten just the background before compositing stars, clouds and buildings.
  const float flatten=darkSky*(1-day)*(1-warm);
  auto top=Panel::blend(0x0b1020,0x354151,day);
  auto low=Panel::blend(0x28364e,0x939fa7,day);
  low=Panel::blend(low,0xcb8d7a,warm*.74f);
  for(int y=-header.rows;y<120;++y){
    auto color=Panel::blend(mix(sky[std::max(0,y)],day,warm),0x101a30,flatten);
    auto grey=Panel::blend(top,low,ease((y+8)*.0095f)*(1-.68f*flatten));
    color=Panel::blend(color,storm?Panel::blend(grey,0x13182d,.34f):grey,veil);
    if(y<0)std::fill_n(header.pixels+(header.rows+y)*header.width,header.width,color);
    else std::fill_n(p.pixels+y*160,160,Panel::pack(color));
  }
  const float starlight=(1-day)*(1-warm)*(1-veil);
  if(starlight>.001f)for(auto &s:stars){
    float k=(.54f+.23f*cosf((ms%3926991)*.0016f+s[0]-16))*starlight;
    p.tint(s[0],s[1],0x9cc5f5,k);
  }
  const Position sun(sunAlt,sunAz,sunPeak),moon(moonAlt,moonAz,moonPeak);
  if(p.style.celestial&&moon.visible&&phase>=0&&phase<=1&&
     (!sun.visible||std::abs(sun.x-moon.x)>=16||std::abs(sun.y-moon.y)>=16))
    orb(p,moon,false,phase,veil);
  if(p.style.celestial&&sun.visible)orb(p,sun,true,0,veil);
  if(clouds){
    air.render(p,day,warm,1-veil);
    cloud::paint(p,header,air.offset,veil,day,warm,storm);
    if(storm&&ms)thunder.render(p,ms,air.offset,halo<Panel>);
  }
  if(p.style.city)district(p,ms,day,p.style.season?month:7,air.speed);
}
} // namespace pixel
