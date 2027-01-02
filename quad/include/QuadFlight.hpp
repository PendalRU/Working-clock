#pragma once
#include "CityLife.hpp"
#include "WideCards.hpp"
#include "Visitors.hpp"

namespace quad::air {
struct Report {
  int altitude=-1, speed=-1, percent=-1;
  bool valid()const {
    return altitude>=0 && altitude<=18288 && speed>=111 && speed<=1296 &&
           percent>=0 && percent<=100;
  }
};
inline Report report;

// Both ESPHome actions use Life's existing queue, admission and timing.
// Never replace the data for an aircraft that is in flight or waiting.
inline void receive(uint32_t when,int heading,const char *to,int paint,const char *from,
                    Report details={}){
  auto& life=crew::city::life;
  if(life.flying)return;
  life.pass(when,heading,to,paint,from);
  if(life.flying)report=details; // A legacy pass also clears the last report.
}

inline float visibility(uint32_t age){
  return age>=14000u?0.f:pixel::visits::ease(std::min(age,14000u-age)/380.f);
}

// Narrow labels above the ordinary 5x7 pixel type. Let M keep its full width.
inline void caption(pixel::Panel& p,int center,const char *s,uint32_t ink){
  int x=center-int(strlen(s))*2;
  for(;*s;++s,x+=4){
    if(*s=='M'){
      constexpr int m[]={17,27,21,17,17};
      for(int y=0;y<5;++y)for(int j=0;j<5;++j)if(m[y]&(16>>j))p.dot(x+j,y,ink);
      x+=2;
      continue;
    }
    int bits=0;
    switch(*s){
      case 'A':bits=025755;break;
      case 'L':bits=044447;break;
      case 'T':bits=072222;break;
      case '(':bits=024442;break;
      case ')':bits=021112;break;
      case 'K':bits=055655;break;
      case '/':bits=011244;break;
      case 'H':bits=055755;break;
      case 'F':bits=074644;break;
      case 'R':bits=065655;break;
      case 'O':bits=025552;break;
    }
    for(int y=0;y<5;++y)for(int j=0;j<3;++j)
      if(bits&(1<<(14-3*y-j)))p.dot(x+j,y,ink);
  }
}

// The first 14 rows already live in the regular title buffer. The track
// below them is drawn through the square renderer's eight-row sky ring.
template<class Row>
inline void draw(pixel::Panel& p,int x,std::string_view origin,uint32_t age,float fade,
                 const Report& data,Row row){
  using namespace pixel;
  const float saved=p.opacity;
  p.opacity*=fade;
  constexpr uint32_t amber=0xffbf55,blue=0x65e3ff,ice=0xeaf9ff;
  caption(p,x+17,"ALT (M)",amber);
  caption(p,x+51,"KM/H",blue);
  caption(p,x+98,"FROM",ice);
  for(int dx:{34,67})for(int y=2;y<13;++y)p.tint(x+dx,y,0x82c9dc,.45f);
  char value[12];
  snprintf(value,sizeof(value),"%d",data.altitude);
  wide_detail::text(p,value,x+17,7,0xffdb86);
  snprintf(value,sizeof(value),"%d",data.speed);
  wide_detail::text(p,value,x+51,7,0x88f4ff);
  constexpr int area=58;
  const int w=visits::cityWidth(origin);
  if(w){
    // Full stops at both ends so a long departure can be read in one pass.
    const float u=std::clamp((int(age)-1600)/10800.f,0.f,1.f);
    const float shift=w<=area?(area-w)/2:(area-w)*u;
    visits::cityName(p,origin,x+70+shift,7,x+70,1.f);
  }else wide_detail::text(p,"--",x+98,7,ice);
  p.opacity=saved;
  // Left to right, like the desktop miniature route. The marker is the
  // estimated fraction of the route at detection time.
  const int jet=8+(111*data.percent+50)/100;
  auto tint=[&](int i,int y,uint32_t color){
    auto &dst=row(y)[i];
    dst=Panel::blend(dst,color,fade);
  };
  for(int i=2;i<=125;++i){
    if(abs(i-jet)<8)continue;
    if(i<jet||i%5<3)tint(i,20,i<jet?0x51e9ce:0x719fbe);
  }
  for(int end:{2,125})for(int j=-1;j<=1;++j)for(int i=-1;i<=1;++i){
    if(abs(i)+abs(j)<=1&&abs(end+i-jet)>=7)
      tint(end+i,20+j,end==2?0x70ffe5:amber);
  }
  // 13x9 overhead jet with a swept wing and forked tail.
  constexpr const char *shape[]={
    "    ##       ",
    "     ##      ",
    "#     ##     ",
    "##     ## ## ",
    "#############"
  };
  for(int y=-4;y<=4;++y)for(int i=0;i<13;++i)
    if(shape[4-abs(y)][i]=='#')tint(jet+i-6,20+y,y==0?0xfff6d2:amber);
}
} // namespace quad::air
