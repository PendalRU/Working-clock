#pragma once
#include "CityLife.hpp"

namespace crew::events {
enum class Street : uint8_t { None, Tool, Boss, Rescue, Truck, Robot, Balloon };

constexpr int length(Street scene) {
  switch(scene) {
    case Street::Tool: return 7200;
    case Street::Boss: return 31000;
    case Street::Rescue: return 5600;
    case Street::Truck: return 8000;
    case Street::Robot: return 6800;
    case Street::Balloon: return 9800;
    default: return 0;
  }
}

namespace detail {
// A forked spanner rotates around the handle. The helper catches the jaw
// and the original owner takes back the handle, so there is only one tool.
inline void spanner(Canvas& c,int x,int y,int rise) {
  for(int k=0;k<=5;++k){
    int up=(k*rise+2)/5;
    c.dot(x-k,y-up,k<2?0xe15236:0xbfe9ff);
  }
  c.dot(x-6,y-rise-1,0xf4ffff);
  c.dot(x-5,y-rise-1,0xc0e1fc);
  c.dot(x-6,y-rise+1,0x93bedf);
  c.dot(x-5,y-rise+1,0xd7faff);
}

inline void tool(Canvas& c,int ms) {
  // Match the crew's ordinary pace of one pixel every 40 ms.
  const int a=mix(-8,39,progress(ms,0,1880))+mix(0,36,progress(ms,4920,6360));
  const int b=mix(-8,25,progress(ms,1340,2660))+mix(0,49,progress(ms,5240,7200));
  bool lost=ms>=1890 && ms<3980;
  Gesture first=ms>=2290 && ms<3050?Gesture::Scratch:
                ms>=4120 && ms<4660?Gesture::Salute:Gesture::Still;
  Gesture second=ms>=4510 && ms<5100?Gesture::Wave:Gesture::Still;
  c.worker(a,floorY,lost?-1:1,0,false,false,first,false,Persona::Builder,{},a!=39,-1);
  const float bend=ease(progress(ms,2690,3030));
  const float lift=ease(progress(ms,3150,3860));
  int crouch=mix(0,2,bend*(1-lift));
  // Compress the legs only while the helper is stationary at x=25.
  // Move just the worker pixels. The gaps show the original skyline.
  Ink saved[9][7];
  constexpr int left=25-3,top=floorY-9;
  if(crouch)for(int j=0;j<9;++j)for(int i=0;i<7;++i)
    saved[j][i]=c.pixels[(top+j)*64+left+i];
  c.worker(b,floorY,1,0,false,false,second,false,Persona::Coffee,{},b!=25);
  if(crouch)for(int j=8;j>=0;--j)for(int i=0;i<7;++i){
    Ink color=saved[j][i];
    if(j>=crouch){
      Ink above=c.pixels[(top+j-crouch)*64+left+i];
      if(above!=saved[j-crouch][i])color=above;
    }
    c.dot(left+i,top+j,color);
  }
  if(ms>=2110 && ms<2740){
    int y=floorY-15+int(ms>=2590);
    c.box(a,y,1,3,0xffcb43);
    c.dot(a,y+4,0xfff8a7);
  }
  int x=a-3,y=floorY-3,rise=4;
  if(ms>=1890 && ms<4280) {
    const float fall=progress(ms,1890,2290);
    const float bounce=progress(ms,2290,2580);
    const float turn=ease(progress(ms,4010,4280));
    x=36-mix(0,2,fall)+mix(0,2,lift);
    y=floorY-3+mix(0,2,fall*fall)-mix(0,2,4*bounce*(1-bounce))-mix(0,3,lift)+mix(0,1,turn);
    rise=mix(4,0,fall)+mix(0,4,turn);
    if(ms>=2690 && ms<4030) {
      // The arms reach to the tool even in the middle of the handoff.
      int grip=mix(floorY-3,y,bend);
      c.reach(b,floorY+crouch,1,grip);
      if(x-5==b+5)c.dot(b+5,grip,0xffecd4);
    }
    if(ms>=3560)c.reach(a,floorY,-1,y);
  }
  spanner(c,x,y,rise);
}

// Use the same wheels and ground-relative coordinates as the regular bus.
using Vehicle=street::detail::Vehicle<Canvas>;
inline void glow(const Vehicle& sprite,int x,int height,Ink color,float strength){
  int col=sprite.origin+sprite.dir*x;
  if(unsigned(col)>=64)return;
  auto& pixel=sprite.c.pixels[(floorY-height)*64+col];
  pixel=Canvas::blend(pixel,color,strength);
}
inline int park(int ms,int span,int approach,int width,int at){
  return mix(-width,at,ease(progress(ms,0,approach)))+
         mix(0,64-at,ease(progress(ms,span-approach,span)));
}

inline void supervisor(Canvas& c,int ms){
  // Start at :59:44 and stop under the colon. The helmet remains visible
  // between the two inside ladders while the foreman follows the repairs.
  int left=park(ms,length(Street::Boss),2000,21,23);
  Vehicle car{c,left,1,left+21};
  const int driver=left+8;
  bool wave=(ms>=2020 && ms<2660)||(ms>=27200 && ms<28100);
  bool watching=ms>=3050 && ms<22400;
  bool blink=ms%4080<130;
  int dir=watching && ((ms-3050)/4300)%2?-1:1;
  bool salute=watching && ((ms>=6250 && ms<7480)||(ms>=13400 && ms<14900));
  auto gesture=wave?Gesture::Wave:salute?Gesture::Salute:blink?Gesture::Blink:Gesture::Still;
  c.worker(driver,floorY-4,dir,0,false,false,gesture);
  int crown=floorY-13-int(watching);
  if(watching){
    car.stripe(6,11,5,0x9d4827);
    car.stripe(7+dir,10,3,0xffbd8a);
    car.stripe(7+dir,11,3,0xffbd8a);
    if(!blink)car.p(8+dir,11,0x1c151b);
  }
  c.box(driver-1,crown,3,1,0xffffff);
  c.box(driver-2,crown+1,5,1,0xe5f8ff);
  c.box(driver-3,crown+2,7,1,0xa6c6e8);
  if(salute)c.dot(driver+dir*3,crown+2,0xffecd4);
  for(int i=0;i<4;++i)car.p(13+i/2,9-i,0x9eddff);
  car.stripe(1,6,16,0x468dff);
  for(int h=3;h<=5;++h)car.stripe(0,h,20,0x2251c5);
  car.stripe(0,2,21,0x112e69);
  car.stripe(1,1,19,0x2d4372);
  car.stripe(0,4,18,0xffaf39);
  car.stripe(18,4,2,0xffffb1);
  car.p(0,3,0xff1622);
  car.wheel(4);car.wheel(16);

  // At :00:07 even the last porter has left. Only then bring in the
  // checklist, mark the job complete and wave the car through.
  if(ms<23000)return;
  int x=mix(75,54,progress(ms,23000,23840))+mix(0,21,progress(ms,27800,28640));
  bool moving=x!=54;
  c.worker(x,floorY,ms<27800?-1:1,0,false,false,
           ms>=24300&&ms<24900?Gesture::Salute:Gesture::Still,false,Persona::Builder,{},moving,-1);
  int l=x-9,top=floorY-8+(moving?x/4%2:0);
  c.box(l,top,7,8,0x874631);
  c.box(l+1,top+1,5,6,0xffe6bb);
  c.box(l+2,top-1,3,2,0x83aacc);
  constexpr int tick[][2]={{1,4},{2,5},{3,4},{4,3},{5,2}};
  for(int i=0;i<5;++i)if(ms>=25200+i*145)c.dot(l+tick[i][0],top+tick[i][1],0x058c4d);
  c.dot(l+6,top+4,0xffecd4);
}

// Both vehicles back out the way they arrived. Their bays never intersect,
// even on simultaneous arrivals and departures. Approach and exit take 2s.
inline int bay(Street kind,int ms,int width) {
  int local=std::min(ms,length(kind)-ms);
  return mix(-width,1,ease(progress(local,0,2000)));
}

inline void rescue(Canvas& c,int ms,uint32_t elapsed){
  int left=bay(Street::Rescue,ms,24);
  Vehicle van{c,63-left,-1,left+24};
  van.stripe(1,12,13,0x9ebee8);
  for(int h=3;h<=11;++h)van.stripe(0,h,15,0xe0f3ff);
  for(int h=3;h<=10;++h)van.stripe(15,h,h<7?8:6-(h-7)/2,0xff442a);
  van.stripe(0,3,23,0xff442a);
  van.stripe(0,2,24,0xb62335);
  van.stripe(1,1,21,0x354572);
  for(int h=6;h<=9;++h)van.stripe(16,h,4-(h-6)/2,0x153b60);
  van.stripe(16,9,3,0x88deff);
  van.p(17,8,0x6bbbc7);
  van.stripe(21,4,2,0xffed96);van.p(0,4,0xff4116);
  van.wheel(4);van.wheel(18);
  // A road hazard sign distinguishes service outages from a medical alert.
  for(int i=0;i<7;++i){
    int w=1+i/2;
    van.stripe(7-w,10-i,w*2+1,0xf24b27);
    if(i>0&&i<6)van.stripe(8-w,10-i,w*2-1,0xffc72b);
  }
  for(int h:{9,8,7,5})van.p(7,h,0x311635);
  if(ms>length(Street::Rescue)-2000)van.p(0,5,0xfffbc3);
  // Keep the beacon pulsing even when the approach animation is held.
  float light=.5f+.5f*sinf((elapsed%1100u)*.005711987f);
  for(int k:{0,1}){
    int x=k?15:3;
    float strength=k?light:1-light;
    Ink color=k?0x238aff:0xff2542;
    van.stripe(x,13,3,Canvas::blend(shade(color,123),color,strength));
    van.stripe(x+1,14,1,Canvas::blend(color,0xf1ffff,strength));
    if(strength>.28f)for(int dir:{-1,1})
      for(int i=1;i<=2;++i)glow(van,x+1+dir*(i+1),14+i,color,(strength-.28f)*(i==1?1.32f:.9f));
  }
}

inline void truck(Canvas& c,int ms,int percent){
  int left=bay(Street::Truck,ms,34);
  Vehicle v{c,left,1,left+34};
  v.stripe(0,3,34,0x1bc5d6);
  v.stripe(0,2,34,0x1f4472);
  v.stripe(1,1,31,0x324870);
  for(int h=4;h<=11;++h)v.stripe(25,h,h<8?9:8-(h-8)/2,0x009db9);
  v.stripe(25,12,7,0x56faff);
  for(int h=7;h<=10;++h)v.stripe(27,h,5-(h-7)/2,0x184364);
  v.stripe(27,10,4,0x99dffa);
  v.p(28,9,0x4caad5);v.p(28,7,0xffab68);
  v.stripe(27,5,2,0x92ffed);v.stripe(32,4,2,0xfff4a7);
  v.p(0,2,0xff3223);
  if(ms>length(Street::Truck)-2000)v.p(0,3,0xfffbc3);
  v.wheel(3);v.wheel(8);v.wheel(29);
  if(percent<0)percent=0;
  if(percent>100)percent=100;
  v.stripe(3,3,20,0x155470);
  v.stripe(3,3,percent/5,0x76ffc0);
  // Ten cartons, each worth 10%. Build lower rows first and close each
  // carton with a light strip of packing tape at the next full ten.
  for(int i=0;i<10 && percent>i*10;++i){
    int x=20-(i%5)*5,h=4+(i/5)*5;
    int units=percent-i*10;
    if(i>=5)v.stripe(x,h-1,4,0x743c22);
    v.stripe(x,h,4,0xc46726);
    if(units>=3)v.stripe(x,h+1,4,0xffa52f);
    if(units>=6){v.stripe(x,h+2,4,0xffb545);v.p(x+1,h+2,0xffe29e);}
    if(units>=10){v.stripe(x,h+3,4,0xffd073);v.p(x+1,h+3,0xfffad8);}
  }
}

inline void robot(Canvas& c,int ms){
  int left=park(ms,length(Street::Robot),2540,18,23);
  Vehicle v{c,left,1,left+18};
  bool stopped=ms>=2540 && ms<4260;
  int stride=stopped?0:(left+18)/3%2?1:-1;
  int bob=stride?((left+18)/3%3==0):0;
  for(int side:{-1,1}){
    int x=7+side*(2+stride),up=stride*side>0;
    v.stripe(x-1,up,3,0xbaa1ff);
    for(int y=1+up;y<=3+bob;++y)v.p(x,y,0x493aad);
  }
  for(int h=3;h<=6;++h)v.stripe(4,h+bob,7,0x7d59ed);
  v.stripe(5,6+bob,5,0xcaa7ff);
  v.stripe(6,5+bob,3,0x3e1681);v.p(6,5+bob,0x7bffaf);
  v.stripe(2,5+bob,2,0xb6acff);
  v.stripe(2,3+bob,1,0x88fff3);v.p(2,4+bob,0xb6acff);
  v.stripe(11,5+bob,2,0xb6acff);
  int tip=stopped?13+int(ms/155%2):13;
  v.p(13,5,0xb6acff);
  v.p(13,stopped?6:4,0xb6acff);
  v.stripe(tip,stopped?7:3,2,0x88fff3);
  int h=7+bob;
  v.stripe(3,h,9,0x7e72ff);
  for(int i=1;i<6;++i)v.stripe(2,h+i,11,0xb7cfff);
  for(int i=1;i<5;++i)v.stripe(3,h+i,9,0x182a5a);
  v.stripe(3,h+6,9,0xe1ffff);
  for(int x:{5,9}){
    v.p(x,h+3,0x3fffff);
    if(ms%2080>160)v.p(x,h+4,0x3fffff);
  }
  v.stripe(6,h+1,3,0x85eaff);
  v.p(7,h+7,0xaf8eff);v.p(7,h+8,0xaf8eff);
  v.p(7,h+9,ms%900<450?0xffde69:0xff5979);
  if(stopped){
    float t=progress(ms,2560,4220);
    int height=mix(10,15,t);
    float alpha=4*t*(1-t);
    for(int y=0;y<3;++y)for(int i=-y;i<=y;++i)glow(v,18+i,height+y,0xff377b,alpha);
    for(int x:{16,17,19,20})glow(v,x,height+3,0xff377b,alpha);
  }
}

inline void balloon(Canvas& c,int ms){
  float t=progress(ms,0,length(Street::Balloon));
  // Drift up above the roofs and behind the lit time. The balloon and
  // basket stay entirely inside the sky mask, including at the edges.
  float x=-14.f+79.f*t;
  int y=int(lroundf(20.f-5.f*ease(progress(ms,900,5200))+1.2f*sinf(12.57f*t)));
  sky::Layer layer(c);
  city::Stamp<13,16> art;
  // Curved gores contract into the neck. The burner lights the envelope.
  static constexpr int radius[]={2,4,5,6,6,6,5,4,3,2,1};
  float fire=.5f+.5f*sinf(.0048f*ms);
  for(int row=0;row<11;++row){
    int r=radius[row];
    for(int i=-r;i<=r;++i){
      int side=abs(i)*10/r;
      Ink color=side>=8?0xdb3152:side>=4?0xffb827:0xff5642;
      if(i<0)color=Canvas::blend(color,0xfff5aa,.21f);
      if(i>0)color=shade(color,188);
      if(row>=8)color=Canvas::blend(color,0xffef6a,fire*.72f);
      art.put(6+i,row,color);
    }
  }
  for(int s:{-1,1})for(int j=11;j<=12;++j)art.put(6+2*s,j,0xd1bb93);
  art.put(6,11,Canvas::blend(0xee5a23,0xffffc5,fire));
  if(fire>.4f)art.put(6,12,0xffb922);
  for(int i=-2;i<=2;++i)art.put(6+i,13,0xffcc79);
  for(int i=-1;i<=1;++i)for(int j=14;j<=15;++j)art.put(6+i,j,0xbb6a36);
  art.put(5,14,0xffab5f);
  art.paint(layer,x,y,false,228);
}
} // namespace detail

inline void drawVan(Canvas& c,int age,uint32_t elapsed){
  if(age>=0 && age<length(Street::Rescue))detail::rescue(c,age,elapsed);
}
inline void drawTruck(Canvas& c,int age,int percent){
  if(age>=0 && age<length(Street::Truck))detail::truck(c,age,percent);
}

inline void drawStreet(Canvas& c,Street scene,int age,int percent=0){
  if(age<0 || age>=length(scene))return;
  switch(scene){
    case Street::Tool: detail::tool(c,age);break;
    case Street::Boss: detail::supervisor(c,age);break;
    case Street::Rescue: drawVan(c,age,uint32_t(age));break;
    case Street::Truck: drawTruck(c,age,percent);break;
    case Street::Robot: detail::robot(c,age);break;
    case Street::Balloon: detail::balloon(c,age);break;
    default:break;
  }
}
} // namespace crew::events
