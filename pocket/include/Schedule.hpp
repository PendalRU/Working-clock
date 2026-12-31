#pragma once
#include "Visitors.hpp"
#include "Nyan.hpp"
#include "Giants.hpp"
#include "Extras.hpp"
#include "NoticeCards.hpp"
#include <cstdio>
#include <cstring>
#include <sys/time.h>
#ifdef ESP_PLATFORM
#include "esphome/core/helpers.h"
#endif

namespace pixel {
struct Schedule {
  // Read once, on first use after boot. City choices survive a restart and
  // don't depend on frame rate, the order of previews or a network service.
  static uint32_t seedFor(const uint8_t mac[6]){
    uint32_t h=2166136261u;
    for(int k=0;k<6;k++)h=(h^mac[k])*16777619u;
    return visits::mix(h);
  }
  static uint32_t deviceSeed(){
#ifdef ESP_PLATFORM
    static const uint32_t local=[](){
      uint8_t mac[6]{};
      esphome::get_mac_address_raw(mac);
      return seedFor(mac);
    }();
    return local;
#else
    return 0; // original studio timeline for repeatable offline previews
#endif
  }
  static uint32_t workKey(uint32_t target,bool demo,uint32_t salt=deviceSeed()){
    // Both sides of the rollover must select the very same crew and route.
    return demo||!salt?target:visits::mix((target+0x9377b1u)^salt);
  }
  // Menu IDs 1..21 are also used by the manual previews. These last
  // four are internal to the live city and share the same timeline.
  enum {Coffee=5,Traffic=22,Sky=23,Pavement=24,Perch=25};
  static constexpr int quietMs=800, clearBy=41500, startGrace=500;
  static constexpr int lengths[]={0,12,24,7,9,38,8,16,17,9,8,8,8,8,8,8,8,8,7,7,7,25};
  int slotMinute=-1,act=0,perchAt=-10;
  uint32_t key=0,began=0,ended=0;
  bool spent=false,resting=false;
  // A full-screen notice or manual preview may preempt the street. Keep
  // the consumed slots so the interrupted scene cannot resume midway.
  void interrupt(uint32_t now){
    perchAt=-10;
    if(act){act=0;ended=now;resting=true;}
  }
  int choice=0,down=0,progress=-1,alarmHour=-1,alarmMinute=-1,paint=0;
  bool mirror=false,right=true,airTraffic=true,flying=false;
  uint32_t choiceAt=0,vanAt=0,truckAt=0,alertAt=0,flyAt=0;
  int shared=0;
  char origin[25]{},city[25]{};
  void choose(int i,uint32_t now){
    interrupt(now);
    choice=i>0&&i<=21?i:0;
    choiceAt=now;
    if(i==21)resetNoticeTaps();
    shared=0;
    flying=false;
  }
  void receiveFlight(uint32_t now,const char* from,const char* to,int heading,int color){
    if(flying||!airTraffic||choice||heading<0||heading>=360||color<0||color>=16||
      strlen(to)>24||strlen(from)>24||!visits::cityWidth(to))return;
    strcpy(origin,from);strcpy(city,to);
    right=heading<180;paint=color;flyAt=now;flying=true;
  }
  void receiveAlert(std::string_view event,uint32_t now){
    // Read only. No button presses or alarm or audio commands leave the screen.
    constexpr const char *names[]={"Air out","Air OK","Washing","Wash done","Dryer done","Door open",
      "Doorbell","Welcome home","Next alarm","Alarm","Snoozed","", "Dance"};
    shared=0;alertAt=now;
    if(!mirror||choice)return;
    for(int j=0;j<13;j++)if(!event.empty()&&event==names[j])shared=j+10;
  }
  void vehicle(const char *state,uint32_t now){
    const bool hadVan=down>0,hadTruck=progress>=0;
    int a=0,b=-1;
    auto *part=strstr(state," / Download ");
    if(part && sscanf(part," / Download %d",&b)!=1)b=-1;
    if(!strstr(state," offline")||sscanf(state,"%d",&a)!=1)a=0;
    down=a>0?a:0;progress=b>=0&&b<=100?b:-1;
    if(!hadVan)vanAt=now;
    if(!hadTruck)truckAt=now;
  }
  bool connected=false;
  uint32_t reported=0,finished=0;
  void status(int count,int pct,uint32_t now){
    if(count < -1 || count>128 || pct < -1 || pct>100)return;
    reported=now;connected=true;
    if(count>0&&down<=0)vanAt=now;
    if(pct>=0&&(progress<0||(progress==100&&pct!=100)))truckAt=now;
    if(pct==100&&progress!=100)finished=now;
    down=count;
    if(pct!=-1||progress!=100||now-finished>=4000)progress=pct;
  }
  void expireStatus(uint32_t now){
    if(connected&&now-reported>=100000){connected=false;down=progress=-1;}
  }
  void summary(char *out,size_t cap,uint32_t now){
    expireStatus(now);
    if(!connected){snprintf(out,cap,"Waiting for server");return;}
    char service[26];
    if(down>0)snprintf(service,sizeof(service),"%d offline",down);
    else snprintf(service,sizeof(service),"%s",down<0?"Health unknown":"Services OK");
    if(progress>=0)snprintf(out,cap,"%s / Download %d%%",service,progress);
    else snprintf(out,cap,"%s",service);
  }
  void alarm(const char *at){
    int h=-1,m=-1;
    if(sscanf(at,"%d:%d",&h,&m)==2&&h>=0&&h<24&&m>=0&&m<60){alarmHour=h;alarmMinute=m;}
    else alarmHour=alarmMinute=-1;
  }
  void update(uint32_t now,bool online){
    if(choice&&now-choiceAt>=uint32_t(1000*lengths[choice]))choice=0;
    if(!mirror||!online||(shared!=22&&now-alertAt>30000))shared=0;
    expireStatus(now);
    if(!airTraffic||int32_t(now-flyAt)>=14000)flying=false;
  }
  int live=0;
  uint32_t liveAge=0;
  bool vehicleOn=false,showVan=true,showTruck=true,allowRare=true;
  void holdParking(uint32_t now){
    if(vehicleOn){
      if(down>0)vanAt=now;
      if(progress>=0)truckAt=now;
    }
  }
  static int duration(int id,uint32_t seed){
    if(id==Perch)return 0; // the bird follows its own two-minute timeline
    if(id==Traffic)return visits::trafficMs(seed);
    if(id==Pavement)return 13900;
    if(id!=Sky)return 1000*lengths[id];
    int kind=seed%64;
    if(kind<3)return 19400;
    if(kind<8)return kind==3?5920:1600;
    if(kind<10)return kind==8?8500:8000;
    if(giants::selected(seed))return giants::duration;
    return kind<16?7500:nyan::selected(seed)?nyan::duration:0;
  }
  static int special(int minute,bool snow,bool rain,uint32_t salt){
    auto hash=visits::mix((uint32_t(minute)+9087u)^salt);
    if(snow&&hash%4==0)return 7;
    if(rain&&hash%5==0)return 6;
    if(hash%19==0)return 3;
    if(hash%23==0)return 4;
    return hash%7==0?Coffee:0;
  }
  // Two slots per seven UTC minutes. Pick an anchor in minutes 0..3,
  // then choose the second slot 2..5 minutes from BOTH adjacent anchors.
  // Hash both anchors with the same device seed across block boundaries.
  static bool opportunity(int minute,uint32_t salt=0){
    if(minute<0)return false;
    const uint32_t block=uint32_t(minute/7)+1583u, hash=visits::mix(block^salt);
    const int a=hash%4,b=visits::mix((block+1)^salt)%4;
    const int firstPossible=2+std::max(a,b);
    const int lastPossible=std::min(6,5+std::min(a,b));
    const int second=firstPossible+int((hash>>8)%(lastPossible-firstPossible+1));
    return minute%7==a || minute%7==second;
  }
  static int startAt(uint32_t seed){return 14000+int((seed>>12)%5000);}
  static int pick(int minute,uint32_t seed,bool rare,bool traffic,bool snow,bool rain,uint32_t salt=0){
    if(!opportunity(minute,salt))return 0;
    if(rare){
      if(duration(Sky,seed))return Sky;
      if(int story=special(minute,snow,rain,salt))return story;
      if(!(minute&1) && (seed>>16)%3==0)return Perch;
      if((seed>>18)%5==0)return Pavement;
    }
    return traffic?Traffic:0;
  }
  // Only delay a newly received route in a possible sky-show window.
  // Reserve the entire slot even when the display has rare visitors disabled.
  // The 14 s route, departure label and trail all use this same origin.
  static uint32_t skyWait(int minute,int t,uint32_t salt){
    if(!opportunity(minute,salt))return 0;
    const auto seed=visits::mix(uint32_t(minute)^salt);
    const int sky=duration(Sky,seed),begin=startAt(seed);
    const int release=begin+startGrace+sky+quietMs;
    if(!sky || t<begin-quietMs || t>=release)return 0;
    return uint32_t(release-t);
  }
  static uint32_t takeoffAt(uint32_t now,int minute,int t,uint32_t salt=0,uint32_t delta=0){
    // Compare relative waits before adding millis() so rollover is harmless.
    return now+std::max(skyWait(minute,t,salt),skyWait(minute,t,salt^delta));
  }
  static uint32_t liveTakeoff(uint32_t now){
    timeval tv{};
    gettimeofday(&tv,nullptr);
    return takeoffAt(now,int(tv.tv_sec/60),int(tv.tv_sec%60)*1000+tv.tv_usec/1000,
                     deviceSeed());
  }
  // If the wall clock steps during a show, the local animation still
  // runs on monotonic time. Keep its final frame and the exit gap.
  void protectSky(uint32_t &at)const{
    if(flying && act==Sky){
      const uint32_t clear=began+duration(Sky,key)+quietMs;
      if(int32_t(clear-at)>0)at=clear;
    }
  }
  bool perching(int minute)const{
    return perchAt>=0 && (minute&~1)==perchAt;
  }
  void start(int id,uint32_t now){
    act=live=id;began=now;liveAge=0;
    spent=true;
  }
  void event(uint32_t now,int minute,int t,int hour,bool snow,bool rain,bool active,bool festive,bool online,
             bool traffic,bool music,uint32_t salt=deviceSeed()){
    live=choice;liveAge=now-choiceAt;
    vehicleOn=active&&online&&((showVan&&down>0)||(showTruck&&progress>=0&&(progress!=100||now-finished<4000)));
    if(live||!active){interrupt(now);return;}
    if(festive){interrupt(now);live=9;liveAge=now%9000;return;}
    if(slotMinute!=minute){
      slotMinute=minute;key=visits::mix(uint32_t(minute)^salt);
      spent=false;
      if(act && act!=2)interrupt(now);
    }
    if(!allowRare || music)perchAt=-10;
    if(act){
      const uint32_t age=now-began;
      // Only a scheduled inspection spans the minute boundary. Playback
      // is monotonic, including any last frames after the characters leave.
      if(age>=uint32_t(duration(act,key)) || (act!=2 && (t<11000||t>=42000))
         || !(act==Traffic?traffic:allowRare) || music)interrupt(now);
      else{
        live=act;liveAge=age;
        // A newly reported status waits for the current scene to exit.
        // Keep its entrance offscreen until the vehicle can actually enter.
        holdParking(now);
        return;
      }
    }
    if(resting&&now-ended>=quietMs)resting=false;
    if(resting){holdParking(now);return;}
    if(vehicleOn){live=1;liveAge=now;return;}
    if(music)return;
    // Reserve the entire hour change for an inspection. Do not start a
    // second half if an alert covered the supervisor's original arrival.
    const int inspectionHour=salt?16+int((salt>>8)%5):18;
    const int inspectionDay=int(salt%3);
    if(allowRare && ((minute+1)/1440)%3==inspectionDay && hour==inspectionHour-1 && minute%60==59){
      if(!spent&&t>=45000&&t<45300)start(2,now);
      return;
    }
    if(allowRare && (minute/1440)%3==inspectionDay && hour==inspectionHour && minute%60==0)return;
    const int begin=startAt(key);
    if(spent||t<begin||t>=begin+startGrace||!opportunity(minute,salt))return;
    spent=true;
    // Busy slots are skipped, never queued into the next minute.
    if(flying)return;
    const int id=pick(minute,key,allowRare,traffic,snow,rain,salt);
    if(id==Perch){perchAt=minute;return;}
    if(id==Coffee || (id && t+duration(id,key)<=clearBy))start(id,now);
  }
  bool nyanPass()const{return live==Sky&&nyan::selected(key);}
  bool giantsPass()const{return live==Sky&&giants::selected(key);}
  void behind(Panel& p){
    if(nyanPass())nyan::pass(p,liveAge,key&0x10000u);
    else if(live==Sky)visits::sky(p,key,14000+int(liveAge));
    else if(live==9)show(p);
  }
  bool dinosaur()const{return live==Sky && key%64==9;}
  void show(Panel &p){
    if(live==Traffic){visits::traffic(p,key,liveAge);return;}
    if(live==Pavement){visits::pavement(p,began+liveAge,key,liveAge);return;}
    // The party layer owns the dancers, including manual preview 8.
    if(live<1||live==Coffee||live==8||live>9)return;
    int d=choice==1?1:down,pc=choice==1?std::min(100,int(liveAge/105)):progress;
    if(!choice&&live==1){
      if(showTruck&&pc>=0&&(pc!=100||liveAge-finished<4000))extra(p,0,liveAge-truckAt,0,pc);
      if(showVan&&d>0)extra(p,0,liveAge-vanAt,d,-1);
    }else extra(p,live-1,liveAge,d,pc);
  }
};
}
