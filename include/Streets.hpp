#pragma once
#include <stdint.h>
#include <initializer_list>

// Self-contained so backdrop() can place foliage behind the crew and traffic.
namespace crew::street {

inline constexpr int ground=61;

constexpr int duration(int kind) {
  return kind==0 ? 5000 : kind==1 ? 7000 : kind==2 ? 8000 : 0;
}

// Leave the two tall skylines and the middle of the stage unobstructed.
// Both trees grow in the low gaps between the towers. The short tree is
// reflected and has a lower fork, so the pair never blows in lockstep.
template<class Surface>
inline void trees(Surface& c,int month,uint32_t ms,bool snow=false) {
  if(month<1 || month>12)return;
  static constexpr uint32_t spring[]={0x742657,0xb6447b,0xde688c,0xffa4b7,0x82bd66};
  static constexpr uint32_t summer[]={0x0b413d,0x116c47,0x279656,0x77bb49,0x48a251};
  static constexpr uint32_t autumn[]={0x842729,0xb54722,0xe37820,0xffb335,0xd95128};
  // Rows start at the highest leaf. Holes allow the city to show through.
  static constexpr const char *large[]={
    "...343...", ".332253..", ".4243323.", "333532124",
    "212232132", ".121.212.", "..1...1.."
  };
  static constexpr const char *small[]={
    "..43...", ".33353.", "4322343", "2223122", ".12.21."
  };
  const bool flowers=month>=3 && month<=5;
  const bool fall=month>=9 && month<=11;
  const bool bare=snow || month==12 || month<=2;
  const auto* palette=flowers?spring:fall?autumn:summer;
  for(int n=0;n<2;++n){
    const int root=n?45:13, fork=ground-4+n, dir=n?-1:1;
    auto put=[&](int x,int y,uint32_t color){c.dot(root+dir*x,y,color);};
    constexpr uint32_t bark=0x9d5a39,lit=0xc47a48;
    for(int y=fork-2;y<=ground;++y)put(0,y,bark);
    put(-1,ground,lit);
    put(1,ground,0x693941);
    for(int side:{-1,1}){
      for(int i=1;i<=3-n;++i)put(side*i,fork+1-i,i==1?lit:bark);
      if(bare){
        put(side*(3-n),fork-3+n,lit);
        put(side*(4-n),fork-2+n,lit);
        put(side,fork-4+n,bark);
        if(snow){
          put(side*(4-n),fork-3+n,0x96d5fa);
          put(side*(3-n),fork-4+n,0xd6f7ff);
          put(side,fork-5+n,0xc0eaff);
        }
      }
    }
    if(bare){
      put(0,fork-3,bark);
      put(0,fork-4,lit);
      put(-1,fork-5,lit);
      if(snow)put(-1,fork-6,0xe3faff);
      continue;
    }
    const int top=ground-10+2*n,radius=4-n;
    const auto* mask=n?small:large;
    const unsigned cycle=(ms%(n?15200u:12700u));
    const bool flutter=cycle>7100 && cycle<8100;
    for(int j=0;j<7-2*n;++j)for(int i=-radius;i<=radius;++i){
      char leaf=mask[j][i+radius];
      if(leaf!='.')put(i+(j==0 && flutter?dir:0),top+j,palette[leaf-'1']);
    }
    // A petal or a curled leaf detaches, flips, drifts, then settles.
    if(!(flowers || fall))continue;
    int t=int(cycle)-(n?1950:7900);
    if(t<0 || t>=3300)continue;
    static constexpr int8_t sway[]={0,1,1,2,2,2,1,1,0,0,1,1,2,3,3,3,3};
    int x=radius+sway[t/200],y=top+3+(ground-top-3)*(t>2600?2600:t)/2600;
    put(x,y,palette[3]);
    put(x+1,y-((t/400)%2 && y<ground),palette[2]);
  }
}

namespace detail {
template<class Surface>
struct Vehicle {
  Surface& c;
  int origin,dir,travel;
  // y is the distance above the last row of the buildings. Empty space
  // is never written, even between spokes or under the chassis.
  void p(int x,int y,uint32_t color) const {
    int col=origin+dir*x;
    if(unsigned(col)<64)c.dot(col,ground-y,color);
  }
  void stripe(int x,int y,int length,uint32_t color) const {
    for(int i=0;i<length;++i)p(x+i,y,color);
  }
  void wheel(int x) const {
    constexpr uint32_t tire=0x12152b;
    stripe(x-1,1,3,tire);
    p(x,2,tire);
    p(x,0,tire);
    p(x,1,0xb7d2ea);
    p(x+((travel/2)%2?1:-1),1,0x475873);
  }
  void taxi() const {
    constexpr uint32_t yellow=0xffb31f,trim=0xbd6016,glass=0x17496c;
    stripe(6,7,3,0xffe379);
    stripe(4,6,7,yellow);
    for(int y:{5,4}){
      stripe(y-2,y,19-2*y,glass);
      for(int x:{y-2,7,16-y})p(x,y,yellow);
      p(y,y,0x79c6d6);
      p(y+4,y,0x70afc3);
    }
    stripe(0,3,15,yellow);
    stripe(0,2,16,yellow);
    stripe(1,1,14,trim);
    for(int x:{5,7,9})p(x,2,0x533337);
    p(0,2,0xff2430);
    stripe(14,2,2,0xfffbd8);
    wheel(3);
    wheel(12);
  }
  void bus() const {
    constexpr uint32_t paint=0xe53940,glass=0x12304e;
    stripe(1,9,20,0xeb9872);
    for(int y=2;y<=8;++y)stripe(0,y,22,paint);
    stripe(0,4,22,0xffbf89);
    stripe(1,1,20,0x912739);
    for(int x:{1,5,9,13,16,19}){
      const bool door=x==13 || x==16;
      const int width=x<13?3:2;
      for(int y=door?2:5;y<=7;++y)stripe(x,y,width,glass);
      stripe(x,7,width,0x397296);
      p(x+(travel/3+x)%width,7,0x83d8f1);
      if(x==5 || x==9)p(x+1,5,0xe99d5c);
    }
    stripe(17,8,4,0xffcd39);
    stripe(19,3,3,0xfff0a3);
    p(0,3,0xff3820);
    wheel(3);
    wheel(18);
  }
  void bicycle() const {
    // One wheel revolution spans about 13 pixels. The two pedals are
    // opposed. On every second stroke the rider dips into the handlebars.
    static constexpr int8_t dx[]={0,1,2,2,2,1,0,-1,-2,-2,-2,-1};
    static constexpr int8_t dy[]={2,2,1,0,-1,-2,-2,-2,-1,0,1,2};
    for(int hub:{2,12}){
      for(int i=0;i<12;++i){
        uint32_t rim=(i+12-travel%12)%6==0?0xd4edff:0x82a8ca;
        p(hub+dx[i],2+dy[i],rim);
      }
    }
    const int crank=(travel/2)%8;
    auto leg=[&](int step,uint32_t jeans){
      static constexpr int8_t xs[]={0,1,1,1,0,-1,-1,-1};
      static constexpr int8_t ys[]={1,1,0,-1,-1,-1,0,1};
      int shoe=7+xs[step],height=2+ys[step];
      int knee=shoe-(height==1);
      stripe(5,6,knee-4,jeans);
      p(knee,5,jeans);
      for(int y=height+1;y<=4;++y)p(shoe,y,jeans);
      stripe(shoe,height,2,0xffdc90);
    };
    leg((crank+4)%8,0x433879);
    constexpr uint32_t metal=0x36dbb9;
    stripe(2,2,6,metal);
    stripe(5,6,6,metal);
    for(int j=0;j<5;++j){
      p(2+(j*3+2)/4,2+j,metal);
      p(7+(j*3+2)/4,2+j,metal);
      p(12-j/2,2+j,metal);
    }
    p(10,7,metal);
    stripe(10,8,2,0xc6faff);
    stripe(4,7,3,0x784551);
    leg(crank,0x567aed);
    int h=(crank==0 || crank==4)?-1:0;
    stripe(5,7,3,0xe6384b);
    stripe(6,8+h,3,0xee4e59);
    stripe(7,9+h,2,0xff7c56);
    p(8,8,0xff8a66);
    stripe(9,8,2,0xffc583);
    stripe(8,10+h,3,0xffb576);
    stripe(8,11+h,3,0xffd69a);
    p(10,11+h,0x493850);
    stripe(7,12+h,5,0xff9f23);
    stripe(8,13+h,3,0xffe06e);
  }
};
} // namespace detail

// Derive the pose from elapsed time so a delayed frame never stalls traffic.
// kind 0 = taxi, 1 = city bus, 2 = bicycle. At the endpoints all wheels
// and lights are completely off screen in both directions.
template<class Surface>
inline void drive(Surface& c,int kind,int ageMs,bool right=true) {
  const int span=duration(kind);
  if(ageMs<0 || ageMs>=span)return;
  const int width=kind==0?16:kind==1?22:15;
  const int travel=(ageMs*(64+width)+span/2)/span;
  const int x=travel-width;
  detail::Vehicle<Surface> vehicle{c,right?x:63-x,right?1:-1,travel};
  if(kind==0)vehicle.taxi();
  else if(kind==1)vehicle.bus();
  else vehicle.bicycle();
}
} // namespace crew::street
