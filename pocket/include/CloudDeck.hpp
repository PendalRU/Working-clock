#pragma once
#include "Panel.hpp"

namespace pixel {
// The square display has eight additional sky rows above the shared canvas.
struct ExtraSky {
  uint32_t *pixels;
  int left,width,rows;
};

namespace cloud {
inline constexpr uint32_t hash(uint32_t n){
  n^=n>>16;n*=0x7feb352du;n^=n>>15;n*=0x846ca68bu;
  return n^(n>>16);
}
inline float clamp(float a){return std::clamp(a,0.f,1.f);}

// Bake the lobes and their shade indices at compile time. No noise field
// or extra frame buffer in the ESP32's RAM.
struct Profile {
  struct Span {uint8_t up,down;};
  Span column[12][99]{};
  constexpr Profile(){
    for(unsigned k=0;k<12;k++)for(int i=0;i<7;i++){
      const auto bits=hash(81*k+i+17);
      const int cx=10+13*i,rx=i==0||i==6?10:14+int(bits%9);
      const int h=6+3*std::min(i,6-i);
      const int top=h+(bits>>9)%8,bottom=h-2+(bits>>16)%8;
      for(int x=cx-rx;x<=cx+rx;x++){
        auto &s=column[k][x];
        const int rr=rx*rx, d=rr-(cx-x)*(cx-x);
        while((s.up+1)*(s.up+1)*rr<=top*top*d)++s.up;
        while((s.down+1)*(s.down+1)*rr<=bottom*bottom*d)++s.down;
      }
    }
  }
};
inline constexpr Profile profiles{};

// Each flash byte describes two neighbouring samples. A changing subpixel
// offset then costs 24 palette entries per cloud instead of two shape
// evaluations and a floating-point blend at every pixel.
struct Masks {
  static constexpr int radius=21;
  struct Row {uint8_t first=99,end=1,keys[98]{};};
  Row rows[12][2*radius+1]{};
  static constexpr int shade(Profile::Span s,int y){
    if(y<=-s.up||y>=s.down)return 0;
    if(y==s.down-1)return 1;
    if(y>=s.down-3||y<=1-s.up)return 2;
    return y*2>=s.down?3:4;
  }
  constexpr Masks(){
    for(int k=0;k<12;k++)for(int y=-radius;y<=radius;y++){
      auto &r=rows[k][y+radius];
      int prev=0;
      for(int i=1;i<99;i++){
        const int c=shade(profiles.column[k][i],y);
        if(c||prev){
          if(r.first>i)r.first=i;
          r.end=i+1;
          r.keys[i-1]=5*c+prev;
        }
        prev=c;
      }
    }
  }
};
inline constexpr Masks masks{};

struct Ink {
  uint32_t rb,g,inv;
  void set(uint32_t color,float alpha){
    const unsigned amount=unsigned(alpha*256);
    inv=256-amount;
    rb=(color&0xff00ff)*amount;
    g=(color&0xff00)*amount;
  }
#if defined(CONFIG_IDF_TARGET_ESP32) || defined(POCKET_TEST_FAST)
  // Replicate the low bits exactly as Panel::expand does. Fold the final
  // division by 256 into the RGB565 shifts to avoid a second conversion.
  inline __attribute__((always_inline)) uint16_t blend565(uint32_t bg)const{
    uint32_t redBlue=((bg&0xf800u)<<8)|((bg&31u)<<3);
    uint32_t green=(bg&0x07e0u)<<5;
    redBlue|=(redBlue>>5)&0x070007u;
    green|=(green>>6)&0x000300u;
    redBlue=redBlue*inv+rb;
    green=green*inv+g;
    return uint16_t(((redBlue>>16)&0xf800u)|((green>>13)&0x07e0u)|((redBlue>>11)&31u));
  }
#endif
  // Keep the exact rounding used by Panel::blend, including RGB565.
  template<class Pixel> static void scan(Pixel *row,const uint8_t *keys,int length,const Ink *palette){
    for(int i=0;i<length;i++){
      if(!keys[i])continue;
      const auto &ink=palette[keys[i]];
#if defined(CONFIG_IDF_TARGET_ESP32) || defined(POCKET_TEST_FAST)
      if constexpr(sizeof(Pixel)==2){
        row[i]=ink.blend565(row[i]);
        continue;
      }
#endif
      uint32_t bg=row[i];
      if constexpr(sizeof(Pixel)==2)bg=Panel::expand(bg);
      uint32_t c=((((bg&0xff00ff)*ink.inv+ink.rb)>>8)&0xff00ff) |
                 ((((bg&0xff00)*ink.inv+ink.g)>>8)&0xff00);
      if constexpr(sizeof(Pixel)==2)row[i]=Panel::pack(c);
      else row[i]=c;
    }
  }
};

struct Bank {int x,y,wind;};
// Distant rolls first, lower hanging ones last. Each layer wraps at 224 px.
inline constexpr Bank banks[]={
  {27,78,0},{105,83,0},{178,76,0},
  {70,59,2},{144,50,2},{214,55,2},
  {18,28,5},{91,37,5},{163,30,5},
  {54,11,8},{123,4,8},{202,0,8}
};

inline void paint(Panel& p,ExtraSky header,const float *wind,float density,
                  float day,float warm,bool storm){
  if(density<.001f)return;
  for(int k=0;k<12;k++){
    const auto &b=banks[k];
    float shift=wind[b.wind];
    int origin=b.x+int(shift)-49;
    float f=shift-int(shift);
    // The light gets progressively cooler towards the zenith. A narrow
    // silver lining and a softer underside give the shapes depth at 1x.
    const float h=clamp(b.y/95.f);
    uint32_t body=Panel::blend(0x11192b,0x353d53,h);
    body=Panel::blend(body,Panel::blend(0x303a4b,0x89929c,h),day);
    body=Panel::blend(body,Panel::blend(0x423e53,0xab7b78,h),warm*.78f);
    body=Panel::blend(body,0x101427,storm?.35f:.06f);
    uint32_t shadow=Panel::blend(body,0x020817,.46f);
    uint32_t silver=Panel::blend(body,Panel::blend(0x788db3,0xf6f5ea,day),.32f);
    uint32_t line=Panel::blend(body,silver,.45f);
    const float alpha=density*(.63f-.14f*h);
    uint32_t tones[]={0,silver,line,shadow,body};
    Ink palette[25];
    for(int i=1;i<25;i++){
      auto c=tones[i/5],prev=tones[i%5];
      if(!c)palette[i].set(prev,alpha*f);
      else if(!prev)palette[i].set(c,alpha*(1-f));
      else palette[i].set(Panel::blend(c,prev,f),alpha);
    }
    for(int left=(origin+224)%224;left>-99;left-=224){
      if(left>=160)continue;
      for(int y=std::max(-header.rows,b.y-Masks::radius);y<=b.y+Masks::radius;y++){
        const auto &r=masks.rows[k][y-b.y+Masks::radius];
        const int minX=y<0?header.left:0,maxX=y<0?header.left+header.width:160;
        const int first=std::max(int(r.first),minX-left),end=std::min(int(r.end),maxX-left);
        if(first>=end)continue;
        const auto *keys=r.keys+(first-1);
        const int x=left+first;
        if(y>=0)Ink::scan(p.pixels+y*160+x,keys,end-first,palette);
        else Ink::scan(header.pixels+(y+header.rows)*header.width+(x-header.left),keys,end-first,palette);
      }
    }
  }
}

// Pick one visible cell per discharge. Hold its local coordinate as the
// wind moves the cloud, even if a different cell comes into view.
struct Thunder {
  uint32_t slot=~0u;
  int bank=0,local=0;
  static int wrap(int x){return (x%224+224)%224;}
  static void arc(Panel& p,int x,int y,int length,uint32_t seed,float a,bool main,int stop){
    const int dir=seed&1?1:-1;
    for(int i=0;i<length && y<=stop;++i,++y){
      if(!(i%5))seed=hash(seed+67);
      const int step=int((seed>>(3*(i%5)))&7);
      int dx=(step<2?-1:step>4?1:0)*dir;
      if(!main && i%3!=0)dx=dir;
      float fade=main?a:a*(1.f-i/float(length));
      p.tint(x-1,y,0x8688ff,fade*.56f);
      p.tint(x+1,y,0x8688ff,fade*.56f);
      if(main){
        p.tint(x-2,y,0x7774ff,fade*.17f);
        p.tint(x+2,y,0x7774ff,fade*.17f);
        if(i==length/3||i==length/2)
          arc(p,x,y,12+int(seed%17),seed^(i==length/3?2u:3u),a*.82f,false,stop);
      }
      p.tint(x,y,0xf6faff,fade);
      x+=dx;
    }
  }
  template<class Glow> void render(Panel& p,uint32_t ms,const float *wind,Glow glow){
    constexpr unsigned interval=2450;
    const uint32_t n=ms/interval, seed=hash(n+157u);
    const int t=int(ms%interval)-int(100+seed%900);
    if(t<0||t>=1390)return;
    if(slot!=n){
      slot=n;
      const int start=3*int(hash(seed+17)%4);
      const int target=33+int((seed>>9)%94);
      for(int k=start;k<start+3;k++){
        int dx=wrap(target-banks[k].x-int(wind[banks[k].wind])+112)-112;
        if(k==start||std::abs(dx)<std::abs(local)){bank=k;local=dx;}
      }
      local=std::clamp(local,-29,29);
    }
    const auto &b=banks[bank];
    const int x=wrap(b.x+int(wind[b.wind])+local);
    const int y=std::max(7,b.y+int(profiles.column[bank][49+local].down)/3);
    const int dir=seed&0x10000?1:-1;
    // A cold glow travels along the cloud. Most stay inside it.
    for(int j=0;j<3;j++){
      float age=(t-j*182)*.002f;
      if(age<=0||age>=1)continue;
      float pulse=4*age*(1-age);
      int cx=x+dir*((j-2)*11+int(8*age)-4);
      int cy=y+int((seed>>(j*4))%7)-3;
      glow(p,cx,cy,17,0x8881ff,.62f*pulse);
      glow(p,cx,cy,8,0xd2dcff,.68f*pulse);
      for(int i=-6;i<=6;++i)
        p.tint(cx+i,cy+int((seed>>((i+6)*2))%3)-1,0xeaf0ff,.56f*pulse*pulse);
    }
    // One forked ground strike in a randomly chosen slot of each group.
    // The path is fixed for the duration of its leader and fading tail.
    if(hash(n/3+19)%3!=n%3||t<780)return;
    int age=t-780;
    float a=clamp((590-age)/440.f);
    a*=a;
    int end=y+(115-y)*std::min(age,108)/108;
    glow(p,x,y,21,0xaba8ff,.8f*a);
    arc(p,x,y,116-y,seed,a,true,end);
  }
};
} // namespace cloud
} // namespace pixel
