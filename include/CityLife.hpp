#pragma once
#include "Crew64.hpp"
#include "Clouds.hpp"
#include "FlightLabel.hpp"
#include "DinoSteps.hpp"

namespace crew::city {
// Ground traffic stays on the street. Flights pass behind the clock.
// City preview options end at Birds. Only the live feed can start Plane.
enum Scene : uint8_t { Live, Taxi, Bus, Bike, Saucer, Rex, Spring, Fall, Sunrise, Sunset, Moonrise, AlarmInfo, Conditions, Birds, Plane };
constexpr int defaultWeatherSeconds=15;
constexpr int airReportMs=6000;
inline int length(Scene scene,int weatherMs=defaultWeatherSeconds*1000){
  if(scene>=Taxi&&scene<=Bike)return street::duration(scene-Taxi);
  if(scene==Plane)return FlightLabel::duration;
  if(scene==Conditions)return weatherMs+airReportMs;
  return scene==Live?0:8000;
}
// A small RGB stamp for the moving sprites. Fractional horizontal travel
// blends into the actual sky. The mask hides every occupied digit pixel.
template<int W,int H> struct Stamp {
  Ink art[H][W]{};
  void put(int x,int y,Ink ink){
    if(unsigned(x)<W && unsigned(y)<H)art[y][x]=ink;
  }
  void paint(sky::Layer& layer,float left,int top,bool mirrored,int opacity)const {
    int start=int(floorf(left)),frac=int(256*(left-start));
    for(int y=0;y<H;++y){
      Ink prior=0;
      for(int x=0;x<=W;++x){
        Ink col=x==W?0:art[y][mirrored?W-1-x:x];
        layer.span(start+x,top+y,prior,col,frac,opacity);
        prior=col;
      }
    }
  }
};

struct Livery { Ink tail, tip; };
inline constexpr Livery liveries[]={
  {0xff2246,0xffcb38}, {0xff6237,0x33f6ef}, {0xff9917,0xff4425}, {0xffdb20,0x418cff},
  {0xb2fb19,0x19c77c}, {0x28eb51,0xffeb3a}, {0x13ed9d,0x34aaff}, {0x0ccbc9,0xff8963},
  {0x36efff,0xff4088}, {0x279fff,0x6ff6e2}, {0x4863ff,0xffb120}, {0x8744ff,0x65ebff},
  {0xc459ff,0xff78b4}, {0xfe26c8,0x48ffbd}, {0xff739b,0x7349ff}, {0xffaf73,0xf33b6d}
};
inline constexpr bool validPaint(int paint){
  return unsigned(paint)<sizeof(liveries)/sizeof(*liveries);
}
inline void aircraft(sky::Layer& layer,int ms,bool leftward,int paint) {
  if(!validPaint(paint))return;
  // Align the centre crossing and direction with the 160-column display.
  const float x=FlightLabel::center(ms,leftward);
  Stamp<31,8> jet;
  auto p=[&](int a,int b,Ink col){jet.put(a+21,b+3,col);};
  const auto& colors=liveries[paint];
  for(int i=1;i<=12;++i)p(-9-i,0,shade(0x99cced,160-i*12));
  for(int i=0;i<4;++i){
    for(int j=0;j<3;++j)p(j-i,-i,0x6799d6);
    p(-7-i/2,-i,colors.tail);
    p(-6-i/2,-i,colors.tail);
  }
  for(int i=-7;i<=8;++i){
    p(i,0,i<5&&i%2==0?0x2662a3:0xf9fcff);
    if(i<8)p(i,1,0x8dbfe3);
    if(i<6)p(i,-1,0xe6f6ff);
  }
  p(5,0,0x1e416e);p(6,0,0x1e416e);
  for(int i=0;i<4;++i)for(int j=0;j<3;++j)p(j-i,i+1,0xb7dcff);
  for(int i=-3;i<0;++i){
    p(i,-3,colors.tip);
    p(i+1,3,colors.tail);
    p(i,4,colors.tip);
  }
  if(ms%1100<180){p(-8,-3,0xff293a);p(9,0,0xffebad);}
  jet.paint(layer,x-(leftward?9:21),FlightLabel::altitude-3,leftward,189);
}

inline void flock(sky::Layer& layer,int ms,bool left,int lane) {
  // Three gulls in loose formation, with staggered upstrokes and glides.
  for(int k=0;k<3;++k) {
    constexpr int offsets[]={0,13,23};
    constexpr int altitude[]={0,8,-4};
    float u=progress(ms,0,length(Birds));
    float x=-11+103*u-offsets[k];
    int cycle=(ms+209*k)%(1450+105*k);
    float flap=cycle<1000?sinf(.01256637f*cycle):0;
    int y=(lane==0?33:lane==1?28:23)+altitude[k]+int(lroundf(1.7f*sinf(.0017f*ms+k)));
    Stamp<11,7> bird;
    constexpr Ink white=0xffefcf,blue=0x9bcce2,shadow=0x5684ae;
    int wing=int(lroundf(2.6f*flap));
    for(int i=1;i<=4;++i) {
      int rise=int(lroundf(wing*(i/4.f)));
      bird.put(5-i,3-rise,i<4?white:blue);
      bird.put(5+i,3-rise,i<4?blue:shadow);
    }
    bird.put(3,4,shadow);bird.put(4,4,blue);bird.put(5,4,white);
    bird.put(5,3,white);bird.put(6,4,white);bird.put(7,3,white);
    bird.put(8,3,0xffad48);
    bird.paint(layer,left?53-x:x,y-3,left,k==0?222:184);
  }
}

inline void saucer(sky::Layer& layer,int ms) {
  float in=ease(progress(ms,0,2630)),out=ease(progress(ms,5490,8000));
  float x=-11+43*in+44*out;
  int y=mix(15,40,ease(progress(ms,500,2660)))-mix(0,23,ease(progress(ms,5500,7530)));
  if(ms>=2750&&ms<=5400)y+=int(lroundf(sinf((ms-2750)*.00237f)));
  float beam=ease(progress(ms,2540,3110))*(1-ease(progress(ms,5000,5480)));
  if(beam>0){
    int lean=mix(-5,5,ease(progress(ms,2800,4920)));
    for(int row=y+6;row<=floorY;++row) {
      int j=row-y-6,w=2+j/3,mid=int(lroundf(x))+lean*j/12;
      for(int i=-w;i<=w;++i){
        if(row<cityTop&&!layer.open(mid+i,row))continue;
        auto& dst=layer.canvas.pixels[row*64+mid+i];
        dst=Canvas::blend(dst,0x63ffe4,beam*(abs(i)==w?.64f:.25f));
      }
    }
  }
  Stamp<19,6> ship;
  for(int row=0;row<6;++row) {
    constexpr int half[]={2,4,5,8,9,6};
    constexpr Ink colors[]={0xadebff,0x55bbeb,0x2765ac,0x9845d8,0xbb84ff,0x6343ad};
    for(int i=-half[row];i<=half[row];++i)ship.put(9+i,row,colors[row]);
  }
  for(int i=6;i<=7;++i)ship.put(i,1,0xe7fff7);
  for(int i=8;i<=10;++i)ship.put(i,2,0x96ed57);
  for(int i=0;i<5;++i)ship.put(1+i*4,4,((ms/210+i)%3)?0xfebb58:0xf2ffff);
  for(int i=7;i<=11;++i)ship.put(i,5,0x4bfada);
  ship.paint(layer,x-9,y,false,mix(198,256,in*(1-out)));
}

inline void wave(Canvas& c,int ms) {
  int px=mix(68,46,ease(progress(ms,400,2440)))+mix(0,23,ease(progress(ms,5800,7780)));
  bool moving=px>46;
  auto gesture=moving?Gesture::Still:(ms/360%2?Gesture::Wave:Gesture::Salute);
  c.worker(px,floorY,ms<5800?-1:1,0,false,false,gesture,false,Persona::Chief,{},moving);
}

inline void dinosaur(Canvas& c,int ms) {
  if(ms<100||ms>=7880)return;
  const DinoSteps step(ms);
  // A long tail, lime scales, gold belly and moving lower jaw.
  // Eight strides cross the city. Towers occlude the feet.
  static constexpr const char *body[]={
    "..............ggggggg..",
    ".............gGGGGGGGg.",
    ".............gGwGggGGGg",
    ".............gGGGGGGGGg",
    ".............gGGG......",
    "..........o.gGGGg......",
    ".g......o.GgGGGgy......",
    ".gg....gGGGGGGGyygg....",
    "..gGgggGGGGGGGyyy.g....",
    "...ggGGGGGGGyyyy.......",
    ".....gggggggyyy........"
  };
  const int ground=40+mix(24,0,ease(progress(ms,100,1610)))+mix(0,24,ease(progress(ms,6290,7880)));
  const int bob=step.lift>.48f?1:0;
  const int base=ground-bob;
  const int x=4+int(lroundf(4*step.travel));
  auto pixel=[&](int a,int b,Ink v) {
    int u=x+a,y=base+b;
    if(unsigned(u)>=64 || y>floorY)return;
    // The dinosaur is behind the front row, in front of the distant towers.
    if(y<floorY+1-skylineHeights[u/4] || y<=49)c.dot(u,y,v);
  };
  for(int k:{1,0}){
    const int hip=k?12:8;
    int toe=hip+step.foot(k,4);
    int floor=14+bob-(step.swing(k)?int(lroundf(2*step.lift)):0);
    const Ink leg=k?0x167452:0x35b554;
    for(int y=10;y<=floor;++y){
      int shin=mix(hip,toe,progress(y,10,floor));
      pixel(shin,y,leg);pixel(shin+1,y,leg);
    }
    pixel(toe+2,floor,0xffdb86);
  }
  bool roar=(ms>2400&&ms<3410)||(ms>4160&&ms<5290);
  for(int j=0;j<11;++j)for(int i=0;body[j][i];++i){
    char p=body[j][i];
    if(p=='.')continue;
    int dy=i<6 && !bob?-1:0;
    pixel(i,j+dy,p=='G'?0x71d752:p=='g'?0x239951:p=='w'?0xfff3cf:p=='o'?0xf66b45:0xffcf5a);
  }
  pixel(15,2,(ms/180)%17?0x172734:0x42a257);
  pixel(21,2,0x204436);
  for(int j=17;j<22;++j) {
    if(roar&&j%2)pixel(j,4,0xf6fff2);
    pixel(j,roar?5:4,roar?0xfb7b54:0xedc959);
  }
  if(roar){
    for(int s:{-1,1})for(int i=0;i<3;++i)pixel(24+i,4+s*(1+i/2),0xffbd53);
    pixel(27,4,0xffe7ac);
  }
}

// Copy the short-lived ESPHome argument before queueing a pass.
struct Destination {
  char name[25]{};
  Destination()=default;
  explicit Destination(const char* text){
    if(!text)return;
    auto letter=[](char ch){return ch>='A' && ch<='Z';};
    unsigned i=0;
    for(;text[i];++i){
      char ch=text[i];
      if(i>=sizeof(name)-1 || (!letter(ch) && ch!=' ' && ch!='-')){
        name[0]=0;return;
      }
      name[i]=ch;
    }
    if(i<2 || !letter(name[0]) || !letter(name[i-1]))name[0]=0;
  }
};

struct Frame {
  Scene scene=Live;
  int age=0;
  bool reverse=false, actual=false;
  int lane=2;
  Destination destination{};
  int paintIndex=0;
  Destination origin{};
  bool labelDrawn=false;
  bool flight()const{return scene==Plane && actual && destination.name[0] && validPaint(paintIndex);}
  void prepare(View& v)const {
    if(scene==Spring||scene==Fall){
      v.trees=true;v.snowy=false;
      v.treeMonth=scene==Spring?4:10;
      v.townMs=uint32_t(age+5850);
    }
    if(scene>=Sunrise&&scene<=Moonrise) {
      auto& h=v.horizon;
      float u=ease(progress(age,0,length(scene)));
      h=Horizon{};h.valid=true;
      if(scene==Sunrise)h.sun={-8+32*u,85+95*u,24};
      if(scene==Sunset)h.sun={24-32*u,180+99*u,24};
      if(scene==Moonrise)h.moon={-3+34*u,92+88*u,31};
    }
  }
  void paint(Canvas& c)const {
    if(scene>=Taxi&&scene<=Bike)street::drive(c,scene-Taxi,age,!reverse);
    if(scene==Saucer)wave(c,age);
    if(scene==Rex)dinosaur(c,age);
  }
  void guests(sky::Layer& layer)const{
    if(scene==Saucer)saucer(layer,age);
    if(scene==Birds)flock(layer,age,reverse,lane);
  }
  void skyBackdrop(Canvas& c,const Horizon& horizon,const sky::CloudBank* clouds,Weather weather,
                   float phase=-1.f,const Frame* street=nullptr)const{
    // Capture only the solids so clouds and aircraft can pass in front
    // of either disc while the time, ladders and crew stay unobscured.
    sky::Layer layer(c);
    horizon.draw(c,phase);
    horizon.glow(c);
    if(clouds)clouds->draw(layer,weather);
    // Let low birds and the saucer pass in front of the celestial disk.
    for(int y=cityTop;y<=sky::Layer::bottom;++y)layer.occupied[y-sky::Layer::top]=0;
    if(flight()){
      // A real flight starts immediately. Keep any earlier flyby visible
      // until it exits, using the same occlusion mask as the aircraft.
      if(street)street->guests(layer);
      aircraft(layer,age,reverse,paintIndex);
      FlightLabel::arrival(layer,destination.name,age,reverse);
      if(!labelDrawn)FlightLabel::departure(c,origin.name,age);
    }else guests(layer);
  }
};

inline uint32_t hash(uint32_t n){
  n^=n>>16;n*=0x7feb352du;n^=n>>15;n*=0x846ca68bu;return n^(n>>16);
}
struct Life {
  uint32_t previewAt=0,flightAt=0;
  bool leftward=false,flying=false;
  Scene preview=Live;
  Destination destination{},origin{};
  int paintIndex=0;
  uint32_t weatherMs=defaultWeatherSeconds*1000u;
  bool showingWeather(uint32_t now) const {
    return preview==Conditions && now-previewAt<weatherMs;
  }
  void test(int choice,uint32_t now,float weatherSeconds=defaultWeatherSeconds){
    flying=false;
    preview=choice>0&&choice<=Birds?Scene(choice):Live;
    previewAt=now;
    // Sample once per request. A slider move during Air Check must not rewind the scene.
    if(preview==Conditions)
      weatherMs=(weatherSeconds>=5 && weatherSeconds<=60 ?
                 uint32_t(lroundf(weatherSeconds)) : defaultWeatherSeconds)*1000u;
  }
  void pass(uint32_t now,int heading,const char* city,int paint,const char* from=""){
    if(heading<0||heading>=360||preview!=Live||flying||!validPaint(paint))return;
    destination=Destination(city);
    if(!destination.name[0])return;
    origin=Destination(from);
    paintIndex=paint;
    flying=true;leftward=heading>=180;flightAt=now;
  }
  // Share the animation clock with Pocket Crew, independently of street
  // slots. A car already on the road can finish its trip below the flight.
  Frame skyFrame(uint32_t now,const Frame& street) const {
    if(!flying)return street;
    return {Plane,int(now-flightAt),leftward,true,2,destination,paintIndex,origin};
  }
  void update(uint32_t now) {
    if(now-previewAt>=uint32_t(length(preview,weatherMs)))preview=Live;
    if(int32_t(now-flightAt)>=int32_t(length(Plane)))flying=false;
  }
  Frame schedule(uint32_t now,uint32_t minute,int t,bool free,bool traffic,bool rare,
                 bool flights,bool night,bool snowy,bool reserved=false) {
    update(now);
    if(!free || !flights || night || preview!=Live)flying=false;
    if(!free)return {};
    if(preview!=Live)return {preview,int(now-previewAt)};
    if(night||snowy||reserved)return {};
    // The street stays clear between 6.15 and 46.90 s even with a dropped bar.
    // Rare guests occupy a single slot per two-hour block, alternating.
    uint32_t block=minute/120u;
    bool guest=rare&&minute%120==hash(block)%120;
    if(guest){
      int age=t-19200;
      if(age>=0&&age<8000)return {block%2?Saucer:Rex,age};
    }
    uint32_t seed=hash(minute);
    bool birds=rare&&minute%4==hash(minute/4)%4;
    Scene kind=birds?Birds:Scene(1+(seed>>16)%3);
    int lane=int((seed>>9)%3);
    int age=t-6600-int((seed>>4)%30000u);
    bool road=!guest&&(birds||(traffic&&seed%5<3));
    if(road){
      if(age>=0 && age<length(kind))return {kind,age,bool(seed&0x80000000u),false,lane};
    }
    return {};
  }
};
inline Life life;
} // namespace crew::city
