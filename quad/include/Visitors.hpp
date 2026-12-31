#pragma once
#include "Panel.hpp"
#include "VisitorArt.hpp"
#include "DinoSteps.hpp"
#include <string_view>

namespace pixel {
namespace visits {

inline uint32_t mix(uint32_t n) {
  n ^= n >> 16;
  n *= 0x7feb352du;
  n ^= n >> 15;
  n *= 0x846ca68bu;
  return n ^ (n >> 16);
}
inline float unit(float u) {return std::clamp(u,0.f,1.f);}
inline float ease(float u) {u=unit(u); return u*u*(3.f-2.f*u);}
inline int px(float x) {return int(std::lround(x));}
inline int wrap(int x) {return (x%160+160)%160;}

// Index zero alone is transparent, including the spaces between bicycle spokes.
template<size_t H,size_t W>
inline void stamp(Panel &p,const uint8_t (&art)[H][W],int left,int top,bool flip=false) {
  for(int y=std::max(0,-top); y<std::min(int(H),120-top); ++y)
    for(int x=std::max(0,-left); x<std::min(int(W),160-left); ++x) {
      auto color=art[y][flip?int(W)-1-x:x];
      if(color) p.pixels[(top+y)*160+left+x]=Panel::expand(sprites::colors[color]);
    }
}

inline int trafficMs(uint32_t key){
  constexpr int length[]={5600,7900,11000};
  return length[(key>>8)%3];
}
inline void traffic(Panel &p,uint32_t key,int age) {
  const int type=(key>>8)%3, width=type==0?35:type==1?49:32;
  const int duration=trafficMs(key);
  if(age<0 || age>duration) return;
  const int dist=(160+width+24)*age/duration;
  const bool left=key&0x200000;
  int x=left?172-dist:dist-width-12;
  if(type==2) {
    stamp(p,sprites::bike[(dist*16/50)%16],x,90,left);
    return;
  }
  const int head=x+(left?0:width-1);
  for(int j=1;j<=10;++j)
    for(int k=-j/7;k<=j/4;++k)
      p.tint(head+(left?-j:j),109+k,0xffeb86,.32f-.028f*j);
  int frame=(dist*8/19)%8;
  if(type==0) stamp(p,sprites::taxi[frame],x,99,left);
  else stamp(p,sprites::bus[frame],x,95,left);
}

inline void bird(Panel &p,uint32_t ms,int species,int x,int feet,bool right,bool flying,int peck=0) {
  int frame;
  if(flying) frame=((ms%10000u)*(260-38*species)/10000u)%8;
  else if(peck) frame=11+peck;
  else {
    int idle=ms%(4910+species*280);
    frame=idle<180?9:idle>2670 && idle<2970?10:idle>3400 && idle<3520?11:8;
  }
  stamp(p,sprites::birds[species*14+frame],x-5,feet-8,!right);
}

// The incoming and outgoing endpoints are both outside the display.
inline void fly(Panel &p,uint32_t ms,int species,int x,int feet,bool right,float u,bool leaving) {
  u=unit(u);
  int side=(right==leaving)?173:-13;
  int cx=x+px((side-x)*u*(.34f+.66f*u));
  int cy=feet+px((27-feet)*ease(u*1.35f)-7.f*sinf(3.141593f*u)+1.2f*sinf(12.f*u));
  if(cx<39 && feet<24) cy=std::max(cy,23);
  bird(p,ms,species,cx,cy,right,true);
}

inline void pavement(Panel &p,uint32_t ms,uint32_t key,int age) {
  if(age<0 || age>13900) return;
  const bool ground=(key&128)!=0;
  constexpr int posts[]={20,83,135};
  int x=ground?30+int(key%96):posts[key%3];
  const int feet=ground?115:100;
  const bool right=x<80;
  const int species=(key>>12)%3;
  if(age<2050) {fly(p,ms,species,x,feet,right,1-age/2050.f,false);return;}
  if(ground) {
    const int elapsed=age-2050, phase=elapsed%2050;
    const int side=right?1:-1;
    const int step=elapsed/2050;
    x+=side*5*step;
    if(age<11800) {
      float hop=unit((phase-1640)/410.f);
      int beak=phase%810;
      int peck=phase>=1640?0:beak<90?2:beak<220?1:0;
      if(step<4 && phase<1200) p.dot(x+side*5,115,0xffcc66);
      bird(p,ms,species,x+side*px(5*hop),feet-px(3*sinf(hop*3.141593f)),right,false,peck);
      return;
    }
    x+=side*5*(4-step);
  }
  if(age>=11800) fly(p,ms,species,x,feet,right,(age-11800)/2100.f,true);
  else bird(p,ms,species,x,feet,right,false);
}

// Keep the exact chosen bar through a rollover. No other digit or worker
// triggers a takeoff. The first frame missing that bar starts the flight.
struct Guest {
  int period=-1, place=-1, leave=0;
};
inline void perch(Panel &p,uint32_t ms,int minute,int t,const uint8_t *masks,uint32_t salt=0) {
  static Guest guest;
  int period=minute/2;
  t+=60000*(minute&1);
  const uint32_t key=mix((uint32_t(period)+71u)^salt);
  const int start=17500+int(key%16000);
  if(t<start || t>=101000 || !masks) return;
  constexpr int centers[]={31,60,99,128};
  constexpr uint8_t bits[]={1,64,8};
  if(guest.period!=period) {
    guest={period,-1,76500+int((key>>8)%20600)};
    int slots[11], n=0;
    for(int i=1;i<12;++i)
      if(masks[i/3]&bits[i%3]) slots[n++]=i;
    if(n) guest.place=slots[(key>>16)%n];
  }
  if(guest.place<0) return;
  const int digit=guest.place/3, part=guest.place%3;
  if(!(masks[digit]&bits[part])) guest.leave=std::min(t,guest.leave);
  if(t>=guest.leave+1950) return;
  const int x=centers[digit], feet=18+part*24, species=(key>>20)%3;
  bool right=digit<2;
  if(t>=guest.leave) fly(p,ms,species,x,feet,right,(t-guest.leave)/1950.f,true);
  else if(t<start+2140) fly(p,ms,species,x,feet,right,1-(t-start)/2140.f,false);
  else bird(p,ms,species,x,feet,right,false);
}

inline void meteors(Panel &p,uint32_t key,int age,bool shower) {
  for(int i=0;i<(shower?9:1);++i) {
    const int a=age-i*540;
    if(a<0 || a>=1600) continue;
    const float bright=unit(a/160.f)*unit((1600-a)/530.f);
    const int start=7+int(mix(key+i)%82);
    const float lean=.66f+.12f*(i%4);
    constexpr uint32_t shades[]={0x6fdeff,0xf8a858,0xa294ff};
    for(int k=0;k<23;++k) {
      float h=a*.049f-k;
      if(h<0) break;
      int x=start+px(h*lean), y=18+px(h);
      const float strength=(23-k)/23.f;
      p.tint(x,y,k<3?0xfffef2:shades[i%3],bright*strength*strength);
      if(!k) for(int dx:{-1,1}) p.tint(x+dx,y,shades[i%3],.38f*bright);
    }
  }
}

inline void dinosaur(Panel &p,int age,bool mirror) {
  if(age<100 || age>=7880) return;
  const crew::DinoSteps step(age);
  const float up=ease((age-100)/1510.f)*ease((7880-age)/1590.f);
  const int cx=45+px(8*step.travel);
  const int ground=104-px(36*up);
  const int cy=ground-px(2*step.lift);
  const int frame=age<2000?0:age<2210?1:age<2550?2:age<2920?3:age<3180?4:
                  age<3340?6:age<3510?5:age<3950?6:age<4290?7:age<5100?8:age<5340?9:0;
  // Reuse the exact silhouette of the expanded city. The dinosaur is never
  // painted across a roof, antenna, tree or window.
  for(int dx=0;dx<68;++dx) {
    const int x=mirror?159-(cx-37+dx):cx-37+dx;
    if(unsigned(x)>=160) continue;
    for(int row=0;row<33 && cy-4+row<sprites::roofs[0][x];++row) {
      auto idx=sprites::dino[frame][row][dx];
      if(idx) p.pixels[(cy-4+row)*160+x]=Panel::expand(sprites::colors[idx]);
    }
  }
  // Hind legs swing through the gaps between buildings. One knee rises
  // while the other foot bears the weight, even during the two roars.
  for(int leg:{1,0}){
    const int hip=leg?-4:-14,ankle=hip+step.foot(leg,8);
    const int footY=ground+28-(step.swing(leg)?px(5*step.lift):0);
    const uint32_t color=leg?0x1e7546:0x46b961;
    for(int y=cy+16;y<=footY;++y){
      float u=(y-cy-16)/float(footY-cy-16);
      int center=hip+px((ankle-hip)*u+10*u*(1-u));
      int w=u<.45f?3:2;
      for(int d=-w;d<=w+(y==footY?3:0);++d){
        int x=cx+center+d;
        if(mirror)x=159-x;
        if(unsigned(x)<160 && y<sprites::roofs[0][x])
          p.dot(x,y,d>w?0xffdc83:color);
      }
    }
  }
}

inline void stomp(Panel &p,int age){
  crew::DinoSteps(age).shake<160,120>(p.pixels);
}

inline void flock(Panel &p,int age,bool right) {
  if(age>=7500) return;
  constexpr int offsets[]={0,10,-10,17,-16};
  for(int i=0;i<5;++i){
    int cx=px(age*.032f)-12-14*i;
    if(!right) cx=159-cx;
    int cy=47+offsets[i]+px(3*sinf(age*.002f+i));
    int flap=((age+i*190)%2000)<1360?px(3*sinf(age*.009f+1.42f*i)):1;
    stamp(p,sprites::swift[flap+3],cx-4,cy-4,!right);
  }
}

inline void fog(Panel &p,uint32_t ms,float wind) {
  // Nine wisps drift independently, including fractional-pixel coverage.
  const int direction=(wind>0)-(wind<0);
  for(int i=0;i<9;++i) {
    const int speed=5+2*(i%3);
    const int shift=(i*62000+640000+direction*int(((ms%480000u)*speed)%480000u))%480000;
    const int left=shift/2000-80, w=45+i*4;
    float f=(shift%2000)*.0005f;
    for(int y=0;y<9;++y) {
      const auto &row=sprites::fog[i*9+y];
      for(int x=std::max(0,-left); x<=w && left+x<160;++x) {
        float a=(x<w?row[x]*(1-f):0.f)+(x?row[x-1]*f:0.f);
        if(a>0) p.tint(left+x,70+i*3+y,0xa0bfd1,a*(.46f/255.f));
      }
    }
  }
}

inline void lightning(Panel &p,uint32_t ms) {
  // The storm is a small cloud and glowing fork. No screen-wide flashes.
  int cx=47+px(5*cosf((ms%77570u)*.00081f));
  for(int y=0;y<16;++y) for(int x=0;x<33;++x) {
    auto idx=sprites::storm[0][y][x];
    if(idx) p.tint(cx-16+x,59+y,Panel::expand(sprites::colors[idx]),y<14?.84f:.58f);
  }
  for(int y=-13;y<=13;++y) for(int x=-13;x<=13;++x) {
    int r=x*x+y*y;
    if(r>=196) continue;
    float k=1.f-r/196.f;
    p.tint(cx+x,78+y,0xf78731,.36f*k*k*k);
  }
  stamp(p,sprites::bolt[0],cx-5,72);
}

inline void settled(Panel &p,uint32_t ms,bool sleet) {
  float strength=sleet?.43f:.97f;
  for(int x=0;x<160;++x) {
    auto roof=sprites::roofs[0][x];
    if(x%7==1 || x%7==5) continue;
    p.tint(x,roof-1,0xc3e6fc,strength*.87f);
    if(!(x%4)) p.tint(x,roof-2,0xd5e8f8,strength*.7f);
    if(((x+ms/110)%79)==0) p.tint(x,roof-1,0xffffff,strength);
  }
}

inline void sky(Panel &p,uint32_t key,int t) {
  const int event=key%64;
  int age=t-14000;
  if(age<0 || age>19400) return;
  if(event<3) {
    int x=-17+194*age/19400;
    if(key&0x10000) x=159-x;
    int y=32-px(7*sinf(age*.00047f)+age*.00037f);
    stamp(p,sprites::balloon[(age%3600)<1420],x-16,y);
  } else if(event<8) {
    meteors(p,key,age,event==3);
  } else if(event==8 && age<8500) {
    const float arrival=ease(age/2540.f), departure=ease((age-6030)/2470.f);
    int x=-23+px(102*arrival+103*departure);
    int y=30+px(48*arrival-47*departure+1.6f*sinf(age*.003f));
    float beam=ease((age-2560)/500.f)*ease((5910-age)/470.f);
    if(beam>0) for(int j=10;j+y<=115;++j) {
      int w=1+(j-7)*8/25;
      int cx=x+px(.24f*j*sinf(age*.00172f));
      for(int k=-w;k<=w;++k) p.tint(cx+k,y+j,0x68f9db,beam*(abs(k)==w?.58f:.28f));
      if((j+age/80)%9==0) p.tint(cx,y+j,0xeeffff,beam*.88f);
    }
    stamp(p,sprites::ufo[(age/200)%4],x-19,y-7);
  } else if(event==9) {
    dinosaur(p,age,key&0x10000u);
  } else if(event>=10 && event<16) {
    flock(p,age,key&0x4000u);
  }
}
} // namespace visits

// The square clock has a few extra rows above the shared 160 x 120 city.
// Extend the same trajectories into those rows before painting any text.
struct ExtraSky {
  uint32_t *pixels;
  int left,width,rows;
};
inline void weatherFx(Panel &p,uint32_t ms,std::string_view condition,float windKmh,float bearing,ExtraSky sky={}) {
  const bool sleet=condition=="snowy-rainy";
  const bool snow=condition=="snowy" || sleet;
  const bool heavy=condition=="pouring" || condition=="lightning-rainy";
  const bool rain=heavy || sleet || condition=="rainy" || condition=="hail";
  const float wind=cityWind(windKmh,bearing);
  if(condition=="fog") visits::fog(p,ms,wind);
  if(condition=="lightning" || condition=="lightning-rainy") visits::lightning(p,ms);
  if(snow) visits::settled(p,ms,sleet);
  if(!rain && !snow) return;
  auto tint=[&](int x,int y,uint32_t ink,float alpha){
    if(y<0){
      if(y>=-sky.rows&&x>=sky.left&&x<sky.left+sky.width){
        auto &c=sky.pixels[(y+sky.rows)*sky.width+x-sky.left];
        c=Panel::blend(c,ink,alpha);
      }
      return;
    }
    if(y>=120)return;
    if(y>=116){
      // Subtle reflections on the curb. Keep the amber second intact.
      if((p.at(x,116)>>16)>=200)return;
      alpha*=.33f;
    }
    p.tint(x,y,ink,alpha);
  };
  // About 20 degrees at 20 km/h. Ease the slope at high speeds so a
  // 4-6 pixel rain streak stays connected even in a gale.
  const float slope=wind*.0225f/(1.f+.0125f*fabsf(wind));
  for(int layer=0;layer<2;++layer) {
    if(layer?!snow:!rain) continue;
    const int n=sleet?50:layer?105:heavy?162:94;
    const float lean=layer?1.5f*slope:slope;
    for(int i=0;i<n;++i) {
      uint32_t seed=visits::mix(i+113u+layer*4096u);
      bool near=(i%4)==0;
      // Allow the whole flake or tail to leave before changing lanes.
      const int length=near?6:4;
      const int start=-sky.rows-(layer?1:0);
      const int height=120-start+(layer?1:length-1);
      unsigned speed=layer?12+seed%9:77+seed%42;
      uint32_t phase=seed+ms*speed;
      int y=start+int((phase/1000u)%height);
      int lane=int(visits::mix(seed^(phase/(height*1000u)))%160u);
      if(layer) {
        int x=visits::wrap(lane+visits::px((y-start)*lean+2.7f*sinf((ms%11088u)*.0017f+(seed%500))));
        tint(x,y,near?0xe6f9ff:0xacdaf1,near?.94f:.65f);
        if(i%8==0) for(int d:{-1,1}) {
          tint(visits::wrap(x+d),y,0xe6f9ff,.52f);
          tint(x,y+d,0xe6f9ff,.52f);
        }
      } else {
        for(int j=0;j<length && y-j>=start;++j) {
          int x=visits::wrap(lane+visits::px((y-start-j)*lean));
          tint(x,y-j,0x76cdfc,(near?.85f:.54f)*(1.f-float(j)/length));
        }
      }
    }
  }
}

// Preview controls use an isolated timeline. Do not disturb live perch state.
inline void visitPreview(Panel &p,int index,uint32_t ageMs,const uint8_t* masks,bool behind){
  if(ageMs>=20000||index<1||index>10)return;
  const int t=int(ageMs);
  if(index==1){
    if(behind||t>=12000)return;
    for(int k=0;k<3;++k){
      int age=t-380*k;
      if(age<0||age>=11100)continue;
      int x=83,y=100;
      if(k==0){
        int slot=1;
        if(masks)for(int j=1;j<4;++j)if(masks[j]&1){slot=j;break;}
        x=slot==1?60:slot==2?99:128;
        y=18;
        if(masks&&!(masks[slot]&1)){x=20;y=100;}
      }
      if(k==2){x=119;y=115;}
      bool right=k!=1;
      if(age<2300)visits::fly(p,ageMs,k,x,y,right,1-age/2300.f,false);
      else if(age>8800)visits::fly(p,ageMs,k,x,y,right,(age-8800)/2300.f,true);
      else visits::bird(p,ageMs,k,x,y,right,false,k==2&&age%1800<480?2:0);
    }
    return;
  }
  if(index<=4){
    if(!behind)visits::traffic(p,uint32_t(index-2)*256u,t);
    return;
  }
  if(!behind)return;
  constexpr int kind[]={8,9,4,3,0,10};
  visits::sky(p,kind[index-5],14000+t);
}
} // namespace pixel

namespace pixel {
namespace visits {

inline int glyph(char c) {
  if(c>='A'&&c<='Z') return c-'A';
  if(c>='a'&&c<='z') return c-'a';
  return c=='-'?26:c==' '?27:-1;
}

inline int cityWidth(std::string_view text) {
  if(text.size()<2 || text.size()>24 || glyph(text.front())>=26 || glyph(text.back())>=26)
    return 0;
  int width=-1;
  for(char c:text) {
    int index=glyph(c);
    if(index<0) return 0;
    width+=sprites::glyphs[index][0]+1;
  }
  return width;
}

inline void cityName(Panel &p,std::string_view text,float start,int top,int clip,float fade) {
  int left=int(floorf(start));
  const float fraction=start-left;
  for(char c:text) {
    const int index=glyph(c);
    if(index<0) return;
    const auto &letter=sprites::glyphs[index];
    const int w=letter[0];
    for(int y=0;y<7;++y) {
      auto color=Panel::blend(0xffffff,0xdaeeff,y/6.f);
      // Fractional scrolling blends each adjacent pair once. Integer
      // placements, including the destination above the jet, stay crisp.
      const int row=letter[1+y];
      for(int x=0;x<=w;++x) {
        if(left+x<clip)continue;
        const float a=x && (row&(1<<(w-x))) ? fraction : 0.f;
        const float b=x<w && (row&(1<<(w-1-x))) ? 1.f-fraction : 0.f;
        if(a+b>0)p.tint(left+x,top+y,color,fade*(a+b));
      }
    }
    left+=w+1;
  }
}

inline float departureFade(uint32_t age){
  if(age>=14000)return 0.f;
  return ease(age/420.f)*ease((14000-age)/420.f);
}

inline void departure(Panel &p,std::string_view origin,int age,int afterTemp) {
  int w=cityWidth(origin);
  if(!w) return;
  const float fade=departureFade(age);
  // Keep the date's original alignment for short names. Use the gap
  // after the weekday (last column 85) before borrowing the weekday.
  const int left=w<=56?104:w<=72?88:afterTemp;
  const int width=160-left;
  const int from=left+(width-15)/2;
  for(int i=0;i<4;++i) for(int y=0;y<5;++y) for(int x=0;x<3;++x)
    if(sprites::fromText[i][y]&(4>>x)) p.tint(from+4*i+x,y,0x66d4e8,fade);
  const float offset=w<=width?(width-w)/2:(width-w)*ease((age-1500)/11000.f);
  cityName(p,origin,left+offset,7,left,fade);
}

inline void aircraft(Panel &p,int age,std::string_view destination,int width,int paint,bool right) {
  constexpr int level=52;
  float center=-23.5f+206.f*age/14000.f;
  if(!right) center=159-center;
  const float left=center-11.5f;
  const int base=int(floorf(left));
  const float f=left-base;
  const auto &body=sprites::plane[(unsigned(paint)&15)*2+(age%1100<170)];
  for(int i=0;i<18;++i) for(int y=0;y<2;++y) {
    int x=px(left)+(right?i-18:41-i);
    p.tint(x,level+y,y?0x71afe2:0xa4cdfc,sprites::trail[y][i]*(.90f/255.f));
  }
  // Blend the two horizontally adjacent placements over the actual sky.
  // Never move the baseline, and keep the text upright for either bearing.
  for(int y=0;y<13;++y) for(int x=0;x<=24;++x) {
    const int a=x<24?body[y][right?x:23-x]:0;
    const int b=x?body[y][right?x-1:24-x]:0;
    if(!(a||b)) continue;
    const auto sky=p.at(base+x,level-6+y);
    auto color=Panel::blend(a?Panel::expand(sprites::colors[a]):sky,
                            b?Panel::expand(sprites::colors[b]):sky,f);
    p.tint(base+x,level-6+y,color,.9f);
  }
  float fade=ease(age/520.f)*ease((14000-age)/520.f);
  cityName(p,destination,px(center-(width-1)*.5f),level-18,0,fade);
}
} // namespace visits

// Route calls come exclusively from the live feed. No generated plane events.
inline void flight(Panel &p,uint32_t elapsedMs,std::string_view origin,std::string_view destination,
                   int paint,bool right,bool header,int afterTemp=48) {
  if(elapsedMs>=14000 || !elapsedMs) return;
  int width=visits::cityWidth(destination);
  if(!width) return;
  if(header) visits::departure(p,origin,int(elapsedMs),afterTemp);
  else visits::aircraft(p,int(elapsedMs),destination,width,paint,right);
}
} // namespace pixel
