#pragma once
#include "Panel.hpp"
#include "MotionData.hpp"
#include "Segments.hpp"
#include <cstdio>
#include <cstring>
namespace pixel::dial {
inline constexpr int center[]={31,60,99,128};
inline constexpr uint32_t ice=0xa7dff8,cyan=0x4dc3df,gold=0xffbe56;

inline void word(Panel &p,const char* text,int x,uint32_t color,float opacity=1.f){
  if(opacity<=0)return;
  for(;*text;++text){
    int index=*text>='0'&&*text<='9'?*text-'0':*text>='A'&&*text<='Z'?*text-'A'+10:
      *text=='.'?36:*text=='-'?37:38;
    for(int y=0;y<14;++y){
      auto row=models::font[14*index+y];
      uint32_t ink=y<=6?Panel::blend(color,0xe0f9ff,(6-y)*.024f):Panel::blend(color,0x0f2341,(y-6)*.019f);
      for(int i=0;i<10;++i)if(row>>i&1){
        if(opacity>=1)p.dot(x+i,y,ink);
        else p.tint(x+i,y,ink,opacity);
      }
    }
    x+=index==38?8:index==36?6:12;
  }
}
// Return the first safe column for a flight label, including the gap
// after the temperature. A missing reading uses the width of "--°".
inline int header(Panel &p,int day,int month,int dow,float temp,int originWidth=0,float fade=0.f){
  static const char *const days[]={"SUN","MON","TUE","WED","THU","FRI","SAT"};
  if(dow<1||dow>7||!day||!month){word(p,"DEMO",57,gold);return 52;}
  char buf[16];
  if(temp>=-90&&temp<=90)snprintf(buf,sizeof buf,"%do",int(lroundf(temp)));
  else strcpy(buf,"--o");
  word(p,buf,4,gold);
  const int afterTemp=4+12*(int(strlen(buf))-1)+8; // six-column degree sign and two blank columns
  word(p,days[dow-1],52,cyan,originWidth>72?1.f-fade:1.f);
  snprintf(buf,sizeof buf,"%02u.%02u",unsigned(day%100),unsigned(month%100));
  word(p,buf,104,ice,originWidth?1.f-fade:1.f);
  return afterTemp;
}
inline void colon(Panel &p,int s,int ms){
  auto color=Panel::blend(0x2e5c80,0x7de1f9,.5f+.5f*cosf(.0031415927f*(ms+(s%2)*1000)));
  for(int y:{32,56}){
    p.box(79,y,2,6,color);p.box(78,y+1,4,4,color);
    p.box(79,y+1,2,1,Panel::blend(color,0xbbf0ff,.33f));
  }
}
inline void curb(Panel &p,int s,int ms,bool enabled){
  float blink=.5f+.5f*cosf(.0062831853f*ms);
  p.box(0,116,160,4,0x162a43);
  for(int i=0;i<60;++i){
    int x=i*160/60,w=(i+1)*160/60-x;
    bool joint=i%5==0;
    float v=!enabled?0.f:i<s?1.f:s==0?std::max(0.f,1.f-ms*.002f):0.f;
    auto stone=Panel::blend(joint?0x5484a1:0x33557d,joint?0x86f4fd:0x0dc8e2,v);
    auto step=Panel::blend(0x122a42,joint?0x1c7094:0x114c6c,v);
    if(enabled&&i==s){stone=Panel::blend(0xffcc3e,0xffffbe,blink);step=0xff901f;}
    p.box(x,116,w,1,stone);p.box(x,117,w,1,Panel::blend(stone,0x0c2c4a,.38f));
    p.dot(x+w-1,117,Panel::blend(stone,0x0c2c4a,.70f));p.box(x,118,w,1,step);
    p.dot(x+w-1,119,0x081325);if(joint)p.dot(x,119,step);
  }
}
inline void seconds(Panel &p,int s,int ms,bool enabled){
  curb(p,s,ms,enabled);
  colon(p,s,ms);
}
// Match quad128/dial.py. Each pair of pointed tips shares one empty socket.
inline uint32_t facet(uint32_t color,int row){
  constexpr uint8_t shade[]={45,23,3,0,9,25,48};
  if(!color)return 0;
  if(row==3||row==2)return Panel::blend(color,0xffffff,row==3?.31f:.13f);
  return Panel::blend(color,0,shade[row]*.01f);
}
inline void bar(Panel &p,int x,int y,int angle,int hue,int radius,int depth=3){
  constexpr uint32_t ridge[][7]={{0x4b86aa,0x74c0da,0xddfcff,0xe3fdff,0xb6ecff,0x60a4cb,0x2d5779},
                                {0xb66618,0xffb326,0xffe27c,0xffe792,0xffc02e,0xee860d,0x9b4711}};
  if(!(hue?p.style.minutes:0)&&!(hue<20?p.style.hours:0))return;
  uint32_t pal[7];
  for(int i=0;i<7;++i){
    const auto cold=p.style.hours==ice?ridge[0][i]:facet(p.style.hours,i);
    const auto warm=p.style.minutes==gold?ridge[1][i]:facet(p.style.minutes,i);
    pal[i]=Panel::blend(cold,warm,hue*.05f);
  }
  const int a=(angle+360)%180;
  if((a==0||a==90)&&depth==3){
    for(int j=-3;j<=3;++j){
      const int span=radius-1-abs(j);
      if(!a)p.box(x-span,y+j,2*span+1,1,pal[j+3]);
      else p.box(x+j,y-span,1,2*span+1,pal[j+3]);
      for(int s:{-1,1}){
        auto tint=!j?Panel::blend(pal[3],pal[6],.18f):Panel::blend(pal[j+3],pal[4],.17f);
        p.dot(x+(a?j:span*s),y+(a?span*s:j),tint);
      }
      if(j==-2||j==-1)p.dot(x+(a?j:-4),y+(a?4:j),Panel::blend(pal[j+3],0xffffeb,.18f));
    }
    return;
  }
  float co=cosf(a*.0174532925f),si=sinf(a*.0174532925f);
  if(co<si){co=-co;si=-si;}
  for(int j=-radius;j<=radius;++j)for(int i=-radius;i<=radius;++i){
    float u=i*co+j*si,v=j*co-i*si;
    int row=int(fabsf(v)+.5f);
    if(row>depth||radius-fabsf(u)<row+.5f)continue;
    int k=(v<0?-1:1)*(depth==1?row*2:row);
    p.dot(x+i,y+j,pal[3+k]);
  }
}
inline void digits(Panel &p,const uint8_t *masks){
  constexpr int offsets[]={0,9,9,0,-9,-9,0}, levels[]={22,34,58,70,58,34,46};
  for(int i=0;i<4;++i)for(int j=0;j<7;++j)if(masks[i]>>j&1)
    bar(p,center[i]+offsets[j],levels[j],offsets[j]?90:0,i<2?0:20,offsets[j]?12:9);
}
inline void rail(Panel &p,int x,int top){
  if(top>=115)return;
  for(int y=113;y>top;y-=5)for(int dx=-2;dx<=2;dx++)p.tint(x+dx,y,0x627e96,.76f);
  for(int y=top;y<115;++y){
    p.tint(x-3,y,0x8dafb9,.85f);p.tint(x+3,y,0x63899c,.86f);
  }
  for(int dx:{-3,3}){p.dot(x+dx,top,0xffc36b);p.dot(x+dx,115,0xff923f);}
}
inline void equipment(Panel &p,int x,int y,int face,int hat){
  // The torch and umbrella are on the helmet. They fold before a lift.
  if(p.style.lamps&&p.style.night){
    int lamp=x+face*4;
    for(int u=1;u<=21;++u){
      int dx=lamp+face*u;
      if(unsigned(dx)>=160)continue;
      int h=1+u/5;
      for(int j=-h;j<=h;++j){
        int dy=y-11+u*2/5+j;
        if(dy<=115)p.tint(dx,dy,0xffe786,(22-u)*.026f*(1.f-abs(j)/(h+.5f)));
      }
    }
    p.box(lamp-1,y-12,3,3,0x4c6075);
    p.box(lamp,y-12,1,3,0xfff77b);p.dot(lamp,y-11,0xffffff);
  }
  if(!p.style.rain)return;
  constexpr uint32_t shades[][3]={{0xda3442,0xff5738,0xffc15c},{0x2269ae,0x38c6d5,0xa0f4ee},
                                   {0xa92869,0xf363b2,0xffc5da},{0x355ab3,0x7d80ff,0xd4d3ff}};
  // Both gaits keep the helmet level. Anchor the canopy to its crown.
  const int h=y-16;
  p.box(x,h-6,1,7,0xbadddf);
  for(int v=0;v<5;++v){
    const int r=std::min(9,3+v*2);
    for(int i=-r;i<=r;++i)
      p.dot(x+i,h-5+v+(i>5),shades[hat][abs(i)*4>r*3?0:abs(i)*3>r?1:2]);
  }
  for(int i=-8;i<=8;i+=4)p.dot(x+i,h+(i>5),0xffeeb6);
}
// Retain the 12-slot track and cargo phase encoding. Lively alternates the
// two measured strides by helmet. One pixel of travel advances one pose.
inline int stride(int x,int face,int hat,bool lively=true){
  const int period=lively?models::walkPeriod[hat]:12;
  const int phase=((face*x+3*hat)%period+period)%period;
  return (phase*12+period/2)/period;
}
inline void person(Panel &p,int x,int y,int face,int hat,int pose,int lean,int grip){
  bool walk=p.style.lively&&pose<12&&y==115;
  if(walk&&p.style.wind>=30){
    const float wind=cityWind(p.style.wind,p.style.windDir);
    if(wind!=0)lean=std::clamp(lean+(wind>0?-1:1)*(p.style.wind>=50?2:1),-2,2);
  }
  int gx=grip?(grip-1)/10-12:0,gy=grip?-1-(grip-1)%10:0;
  int hold=grip?(gx>=lean?1:-1):0;
  int slot=!hold?0:hold*face<0?1:2;
  const uint8_t* src;
  if(walk){
    const int n=models::walkPeriod[hat];
    src=models::walkBody+(models::walkStart[hat]+slot*n+(pose*n+6)/12)*210;
  }else src=models::body+((hat*3+slot)*28+pose)*210;
  for(int v=0;v<14;v++)for(int u=-7;u<=7;u++){
    int ink=*src++;
    if(ink)p.dot(x+face*u+(v<9?lean:0),y-13+v,models::palette[ink]);
  }
  if(walk&&!grip)equipment(p,x+lean+face*(hat&1),y,face,hat);
  if(grip){
    int x0=lean+hold;
    int len=std::max(1,std::max(abs(gx-x0),abs(gy+7)));
    for(int i=0;i<=len;i++)p.dot(x+x0+(gx-x0)*i/len,y-7+(gy+7)*i/len,0xff8422);
    p.dot(x+gx,y+gy+1,0x29395b);p.dot(x+gx-hold,y+gy,0xffbb6d);p.dot(x+gx,y+gy,0xfff4d2);
  }
}
inline constexpr int danceHome[]={26,56,103,133};
inline int gate(int side){return side<0?-23:182;}
inline int gateSide(int x){return x<80?-1:1;}
inline int walkFrames(int x,int target){return (abs(target-x)*4+4)/5;}
// On the 09:59 relay a carrier can leave the leftmost ladder as late as
// frame 419. A walk to the far gate needs another 121 frames at 25 px/s.
inline constexpr int walkEndMs(int current,bool lively){
  return lively&&current==10*60?12250:11000;
}
struct Leg {
  int8_t side;
  bool drop;
  uint8_t wait;
};
inline constexpr int maxWait=20, recovery=34;
struct Play {
  const models::Tape *tape=nullptr;
  const uint8_t *data=nullptr;
  int frame=0,dx=0,digit=-1;
  bool full=false;
  uint32_t route=0;
  uint16_t cast=0;
  uint8_t hatMap[4]={0,1,2,3};
  int8_t stumble=-1;
  bool noOtherDrops=false;
  void clearCast(){
    cast=0;
    for(int i=0;i<4;i++)hatMap[i]=i;
  }
  void sample(uint8_t *masks,int code,int at,int pos){
    clearCast();stumble=-1;noOtherDrops=false;
    frame=at;digit=pos;full=code>=22;dx=full?16:center[pos]-112;
    tape=&models::clips[code];
    const int i=std::clamp(frame,0,479);
    data=tape->frames+tape->offset[i];
    if(full){
      if(code==22)++data;
      for(int k=code==22?1:0;k<4;k++)masks[k]=*data++;
    }else masks[pos]=*data++;
  }
  // Every recorded worker has two distinct walk indices, even when
  // several workers in a relay share the same helmet. Never re-roll a
  // gate between layers, on the minute boundary or after a skipped frame.
  Leg leg(int id,bool lively)const{
    const auto &w=tape->walks[id];
    uint32_t h=route+uint32_t(id)*0x9e3779b9u;
    h^=h>>16;h*=0x85ebca6bu;h^=h>>13;h*=0xc2b2ae35u;h^=h>>16;
    int direction=lively&&route?((h>>31)?1:-1):int(w.side);
    if(id==stumble)direction=dx+w.x>=80?-1:1;
    const int path=direction>0?159-dx-w.x:dx+w.x;
    const bool drop=id==stumble || (!noOtherDrops&&lively&&route&&w.radius&&path>=66&&h%20==0&&
        (w.out?520-w.frame:w.frame+60)>(path+22)*4/5+35);
    return {int8_t(direction),drop,0};
  }
  // Dance and break assignments reserve their own walks to the store.
  int firstWalk(const models::Walk &w)const{
    const int x=dx+w.x;
    return w.frame-walkFrames(0,std::max(x,159-x)+23)-(w.radius?recovery:0)-(route?maxWait:0);
  }
  void street(Panel &p,const models::Walk &w,int layer,Leg leg)const{
    int steps=(frame-w.frame)*(w.out?1:-1);
    if(steps<=0)return;
    const int direction=leg.side;
    const int base=dx+w.x;
    const int path=direction>0?159-base:base;
    const int radius=abs(w.radius);
    const int side=w.radius<0?-1:1;
    const int hue=(full?w.tint:digit>=2)*20;
    const int pause=path*2/5;
    const bool waiting=steps<=leg.wait;
    steps=std::max(0,steps-int(leg.wait));
    int age=-1;
    if(leg.drop && steps>=pause){
      if(steps<pause+recovery)age=w.out?steps-pause:recovery-1-(steps-pause);
      steps=std::max(pause,steps-recovery);
    }
    const int x=base+direction*((steps*5+2)/4);
    if(x<-22||x>181)return;
    const int face=w.out?direction:-direction;
    const int hat=hatMap[int(w.hat)],phase=waiting?24:stride(x,face,hat,p.style.lively);
    if(age<0){
      if(layer==1 && radius)bar(p,x+side*(radius==9?6:7),107,-side*(21+int(2*sinf(phase*.523599f))),hue,radius);
      if(layer==2)person(p,x,115,face,hat,phase,0,radius?(12+side*3)*10+6:0);
      return;
    }
    const float up=std::clamp((age-23)/9.f,0.f,1.f);
    float amount=age<=6?age/6.f:1.f-up*up*(3.f-2.f*up);
    int sx=x+side*int(lroundf((radius==9?6:7)+(radius==9?6:8)*amount));
    int sy=107+int(lroundf(5*amount*(age<=6?amount:1)));
    if(age>6&&age<15)sy-=int(lroundf((age<=11?2.25f:1)*sinf((age<=11?(age-6)/5.f:(age-11)/3.f)*3.141593f)));
    int angle=-side*int(lroundf(21*(1-amount)));
    if(layer==1)bar(p,sx,sy,angle,hue,radius);
    if(layer!=2)return;
    int lean=side*(age>=12&&age<30);
    person(p,x,115,age>=4&&age<=30?side:face,hat,24,lean,age>=18||age<3?(12+side*4)*10+int(6-amount*3):0);
    if(age>=8&&age<=20){
      int y=92-int(2*sinf((age-8)*.261799f));
      p.box(x-1,y,3,5,0xf35725); p.box(x,y,1,4,0xffe858);
      p.box(x-1,y+7,3,2,0xffb62c);p.dot(x,y+7,0xfffce0);
      if(age<14)for(int a:{-1,1})for(int i=0;i<3;i++)p.dot(x+a*(i+4),y+2-i,0xffc54f);
    }
  }
  void paint(Panel &p,int layer,const Leg *legs=nullptr) const{
    const uint8_t *q=data+3;
    if(layer==0)for(int i=0;i<data[0];++i)rail(p,dx+q[2*i]-44,q[2*i+1]);
    q+=data[0]*2;
    if(layer==1)for(int i=0;i<data[1];++i){
      auto b=q+5*i;
      bar(p,dx+b[0]-44,b[1],b[2],full?b[3]:digit<2?0:20,b[4]/4,b[4]%4);
    }
    q+=data[1]*5;
    if(layer==2)for(int i=0;i<data[2];++i){
      auto a=q+5*i;int face=a[2]<112?1:-1;
      const int x=dx+a[0]-44,hat=hatMap[a[2]%112/28],pose=a[2]%28;
      // Short walks inside transfers must follow the actual actor and the
      // wider panel's coordinates, even after a dancer has taken the role.
      person(p,x,a[1],face,hat,pose<12&&p.style.lively?stride(x,face,hat):pose,int(a[3])-4,a[4]);
    }
    if(!layer)return;
    for(auto w=tape->walks;w->side;w++){
      int id=int(w-tape->walks);
      auto trip=legs?legs[id]:leg(id,p.style.lively);
      if(cast&(1u<<(id/2))){
        if(!w->radius)continue;
        int gateX=dx+w->x;
        int side=w->out?gateSide(gateX):gateSide(danceHome[hatMap[int(w->hat)]]);
        trip={int8_t(side),false,0};
      }
      street(p,*w,layer,trip);
    }
  }
};
struct Work {
  uint8_t masks[4]{};
  Play parts[4]{};
  int count=0;
  void plan(int before,int after,int since,uint32_t seed,bool lively=true){
    int from[]={before/600,before/60%10,before%60/10,before%10};
    int to[]={after/600,after/60%10,after%60/10,after%10};
    count=0;
    for(int j=0;j<4;++j)masks[j]=scene::masks[from[j]];
    if(before==after)return;
    int frame=(since+15000)/50;
    int special=before==1439?24:before==599?23:
      before==59||before==659||before==1259?22:-1;
    if(special>=0){parts[count].route=lively?seed:0;parts[count++].sample(masks,special,frame,0);return;}
    for(int j=0;j<4;++j){
      if(from[j]==to[j])continue;
      int code=from[j]==5&&to[j]==0?10:from[j];
      seed=1664525u*seed+1013904223u;
      parts[count].route=lively?seed:0;
      parts[count++].sample(masks,code*2+(lively?(seed>>31):0),frame,j);
    }
  }
  // Used by scene previews only. Choose a long enough street for the
  // stumble and recovery to finish before the worker reaches the ladder.
  void forceDrop(bool outbound){
    bool picked=false;
    for(int i=0;i<count;++i){
      auto &part=parts[i];part.noOtherDrops=true;
      for(auto w=part.tape->walks;!picked&&w->side;++w){
        if(!w->radius||bool(w->out)!=outbound)continue;
        const int x=part.dx+w->x, path=std::max(x,159-x);
        if((outbound?519-w->frame:w->frame+60)<walkFrames(0,path+23)+34)continue;
        part.stumble=int(w-part.tape->walks);picked=true;
      }
    }
  }
  // Four single digits need at most 4 x 4 actors. The largest relay has
  // eleven. Keep the two walks per person in a compact, frame-local table.
  struct Streets {
    Leg legs[32];
    uint8_t begin[4];
  };
  void streets(Streets &result,bool lively)const{
    // At 25 px/s each 50 ms frame covers five quarter pixels. Sort the
    // gate crossings in those units, separately per gate and direction.
    // Spread matching tracks by 10 px. Bring an arrival forward or let a
    // worker pause at the ladder foot before leaving. The lift, relay and
    // pace never move, and even a stumble must fit within the time budget.
    struct Crossing {int16_t at;uint8_t index,budget;};
    Crossing order[32];
    int n=0,used=0;
    for(int k=0;k<count;++k){
      const auto &part=parts[k];
      result.begin[k]=uint8_t(used);
      const auto &tape=*part.tape;
      for(int id=0;tape.walks[id].side;++id){
        const auto &w=tape.walks[id];
        auto &leg=result.legs[used++];
        leg=part.leg(id,lively);
        if(!lively||!part.route||part.stumble>=0)continue;
        const int distance=std::abs(gate(leg.side)-part.dx-w.x);
        const int pause=leg.drop?recovery:0;
        const int finish=&tape==models::clips+23?walkEndMs(600,true)/50+300:520;
        const int room=(w.out?finish-1-w.frame:w.frame+59)-(distance*4+4)/5-pause;
        const int lane=2*w.out+(leg.side>0);
        const int time=lane*4096+5*((w.out?w.frame:-w.frame)+pause)+4*distance;
        int j=n++;
        while(j>0&&order[j-1].at>time){order[j]=order[j-1];--j;}
        order[j]={int16_t(time),uint8_t(used-1),uint8_t(std::clamp(room,0,maxWait))};
      }
    }
    int next=-32768;
    for(int i=0;i<n;++i){
      const auto &entry=order[i];
      const int wait=std::clamp((next-entry.at+4)/5,0,int(entry.budget));
      result.legs[entry.index].wait=uint8_t(wait);
      next=entry.at+wait*5+40;
    }
  }
  void paint(Panel &p)const {
    Streets routes;
    streets(routes,p.style.lively);
    for(int pass=0;pass<3;++pass)for(int i=0;i<count;i++)
      parts[i].paint(p,pass,routes.legs+routes.begin[i]);
  }
};
}
