#pragma once
#include "Dial.hpp"
#include "Panorama.hpp"
#include "Visitors.hpp"
#include "WideCards.hpp"
#include "Schedule.hpp"
#include "Controls.hpp"
#include "Party.hpp"
#include "QuadSparks.hpp"
#include "PocketAlarm.hpp"
namespace pixel {
struct Sample {
  float value=NAN;
  uint32_t when=0;
  void set(float v,uint32_t ms){value=v;when=ms;}
  int get(uint32_t now,bool online,int scale,uint32_t ttl,int fallback=-1){
    if(now-when>=ttl)value=NAN;
    if(!online||!std::isfinite(value)||fabsf(value)>50000)return fallback;
    return int(lroundf(value*scale));
  }
};
inline Sample co2,temperature,rh;
inline float kmh(float speed,std::string_view u) {
  if(!(speed>=0&&speed<1000))return NAN;
  return speed*(u=="m/s"?3.6f:u=="mph"?1.609344f:u=="kn"||u=="knots"?1.852f:1.f);
}
struct Input {
  bool online=false,weather=true,animate=true,visitors=true,seconds=true;
  float temp=NAN,wind=NAN,windDir=NAN,cover=NAN,lat=NAN,lon=NAN;
  int duration=15,limit=-1;
  std::string_view condition;
};
struct Scene:Controls {
  Party party;
  giants::Player duel;
  crew::Notices queue;
  int localHour=7,localMinute=0;
  bool justAir=false;
  void cancel(){
    preview=checking=request=justAir=false;
    cityDemo=eventDemo=0;
    cues.interrupt(clockMs);
    cues.flying=false;
  }
  void clearAir(){
    queue.clearAir(clockMs);
    if(cues.shared==10||cues.shared==11)cues.shared=0;
  }
  void dismiss(){
    queue.clear();cues.shared=0;checking=request=justAir=false;
  }
  void airOnly(){
    cancel();cues.choose(0,clockMs);
    request=justAir=true;
  }
  void alert(int code,uint32_t now){
    if(code>=1&&code<=9)queue.push(crew::Notice(code),now);
  }
  void testCity(int id,uint32_t now){
    cancel();cues.choose(0,now);demoAt=now;
    if(id==12)request=true;
    else if(id>0&&id<=13)cityDemo=id;
  }
  void testEvent(int id,uint32_t now){
    cancel();cues.choose(0,now);demoAt=now;
    if(id>0&&id<=giantsPreview)eventDemo=id;
  }
  uint32_t clockMs=0;
  Input data;
  Schedule cues;
  bool request=false,checking=false,preview=false;
  uint32_t started=0,previewAt=0,length=0;
  int lastSky=-1;
  crew::Horizon sky;
  float nextAltitude=0,moon=0;
  template<class Local>
  const char* render(Panel& p,uint32_t now,time_t epoch,int ms,Local local){
    const bool valid=epoch>=1735689600;
    auto here=local(epoch);
    clockMs=now;
    expire(now);
    cues.update(now,data.online);
    if(const char *state=pixel::alarm.draw(p,now)){
      party.reset();cancel();dismiss();cues.choose(0,now);
      return state;
    }
    const auto demoAge=now-demoAt;
    auto air=[&](uint32_t elapsed){
      airCard(p,elapsed,co2.get(now,data.online,1,600000),
            temperature.get(now,data.online,10,1800000,-1000),rh.get(now,data.online,1,1800000),data.limit);
    };
    const auto notice=queue.tick(now,alertSeconds,alerts&&data.online);
    if(notice==crew::Doorbell){
      cues.interrupt(now);
      request=checking=justAir=false;
      cues.flying=false;
      party.reset();noticeCard(p,6,queue.elapsed(now),0,0);
      return "Doorbell";
    }
    if(request){
      cityDemo=eventDemo=0;
      cues.choose(0,now);
      checking=true;request=false;preview=false;started=now;
      length=justAir?0:1000u*(data.duration>=5&&data.duration<=60?data.duration:15);
      justAir=false;party.reset();
    }
    const auto age=now-started;
    if(checking&&age<length){
      auto &slots=crew::forecast::feed.page(epoch,local,data.lat,data.lon);
      weatherCard(p,age,data.condition,data.temp,data.wind,slots);
      return "Weather";
    }
    // Only append an air card when the clock has indoor measurements.
    // The dedicated Air check button can also display missing readings.
    if(checking&&age<length+6000u&&(!length||co2.get(now,data.online,1,600000)>0||
       temperature.get(now,data.online,10,1800000,-1000)!=-1000||rh.get(now,data.online,1,1800000)>=0)){
      air(age-length);return "Air Check";
    }
    checking=false;
    if(notice!=crew::None){
      cues.interrupt(now);
      constexpr int art[]={-1,0,1,3,7,2,4,5,-1,6};
      cues.flying=false;party.reset();
      if(notice==crew::AirCheck)air(queue.elapsed(now));
      else noticeCard(p,art[int(notice)],queue.elapsed(now),0,0);
      return crew::Notices::label(notice);
    }
    const int page=cues.choice?cues.choice:cues.shared;
    if(cityDemo==11 || (page>=10&&page<=21)){
      cues.interrupt(now);
      bool own=cityDemo==11||cues.choice;
      party.reset();
      noticeCard(p,cityDemo==11?8:page-10,cityDemo==11?demoAge:now-(cues.choice?cues.choiceAt:cues.alertAt),
          own?localHour:cues.alarmHour,own?localMinute:cues.alarmMinute);
      return cityDemo==11?"Next alarm":page==21?"Tap check":cues.choice?"Scene preview":"Alert";
    }
    if(now-previewAt>=29000)preview=false;
    const bool inspect=cues.choice==2;
    const bool drop=eventDemo==5||eventDemo==6;
    const bool gust=eventDemo==7;
    const bool coffee=cues.choice==Schedule::Coffee;
    const bool demo=preview||!valid||inspect||drop||gust||coffee;
    const int minute=int(epoch/60);
    if(lastSky!=minute||(!sky.valid&&valid&&std::isfinite(data.lat)&&std::isfinite(data.lon))){
      lastSky=minute;
      moon=crew::moonPhase(epoch);
      sky=crew::Horizon::at(epoch-here.second,data.lat,data.lon);
      nextAltitude=crew::Horizon::at(epoch-here.second+60,data.lat,data.lon).sun.altitude;
    }
    int t=here.second*1000+ms;
    uint32_t anim=data.animate||demo?now:0;
    float light=sky.valid?sky.sun.altitude+(nextAltitude-sky.sun.altitude)*t/60000.f:
        (valid?std::clamp(35.f*cosf((here.hour+here.minute/60.f-13)*.261799f),-16.f,30.f):-15.f);
    float cover=data.cover>=0?data.cover:data.condition=="partlycloudy"?44:
                data.condition.empty()||data.condition=="clear-night"||data.condition=="sunny"?0:85;
    auto sun=sky.sun,lunar=sky.moon;
    float phase=moon;
    int month=valid?here.month:8;
    if(cityDemo==6)month=4;
    if(cityDemo==7)month=10;
    if(cityDemo>=8&&cityDemo<=10){
      float f=demoAge*.0001f;
      if(cityDemo==10){
        light=-16;phase=.6f;lunar={30*f,85+65*f,36};
      }else{
        const bool rise=cityDemo==8;
        light=-6+25*(rise?f:1-f);
        sun={light,rise?85+50*f:220+50*f,28};lunar.altitude=-90;
      }
    }
    if(gust)light=-14;
    const bool simulated=effect>=4;
    const bool skyEnabled=(data.weather&&effect!=1)||simulated;
    const bool clouds=skyEnabled&&effect!=3;
    const bool rainFx=skyEnabled&&effect!=2;
    const auto condition=effect==4?std::string_view("rainy"):effect==5?std::string_view("snowy"):data.condition;
    const bool snowy=rainFx&&(condition=="snowy"||condition=="snowy-rainy");
    const bool wet=rainFx&&(condition=="rainy"||condition=="pouring"||condition=="lightning-rainy");
    auto &style=p.style;
    style.hours=tint(0);style.minutes=tint(3);
    style.lively=lively||gust||drop;
    style.celestial=celestial||(cityDemo>=8&&cityDemo<=10);
    style.season=season||cityDemo==6||cityDemo==7;
    style.lights=windows;style.lamps=lamps||gust;
    style.rain=wet;style.night=light<=-4;
    style.wind=gust?48:(skyEnabled&&std::isfinite(data.wind)?data.wind:0);
    style.windDir=gust?90:data.windDir;
    int current=here.hour*60+here.minute;
    if(demo){
      t=gust?45000+int(demoAge):inspect?45000+(now-cues.choiceAt):42000+(preview?now-previewAt:now%29000);
      current=t>=60000?1260:1259;
      if(coffee){t=34000+int(now-cues.choiceAt);current=1224+(t>=60000);}
      t%=60000;
    }
    dial::Work crew;
    const int dt=t>=42000?t-60000:t;
    if(drop){
      const bool outbound=eventDemo==6;
      crew.plan(outbound?1260:1261,outbound?1261:1262,int(demoAge)-15000,3);
      crew.forceDrop(outbound);
    }else if(eventDemo!=giantsPreview&&(!cues.choice||inspect||coffee||cues.choice==8)&&(data.animate||demo)&&dt<dial::walkEndMs(current,style.lively)){
      int b=dt<0?current:(current+1439)%1440;
      int a=(b+1)%1440;
      if(!demo){
        auto other=local(epoch+(dt<0?60:-60));
        int neighbour=other.hour*60+other.minute;
        if(neighbour!=(dt<0?a:b)){a=b=current;}
      }
      crew.plan(b,a,dt,coffee?1225u:Schedule::workKey(uint32_t(minute+(dt<0)),demo),style.lively);
    }else crew.plan(current,current,0,0);
    const bool city=data.visitors&&data.animate&&!demo&&!cityDemo&&!eventDemo;
    const bool dancing=(data.animate||cues.choice==8) && !demo && !cityDemo && !eventDemo &&
         (cues.choice==8||(!cues.choice&&dance&&data.online&&(musicOn||cues.shared==22)));
    if(!data.animate||!data.online||demo||cityDemo||eventDemo)cues.flying=false;
    bool newYear=fireworks&&here.month==1&&here.day_of_month==1&&here.hour==0&&here.minute<10;
    cues.showVan=van;cues.showTruck=truck;cues.allowRare=rare;
    cues.event(now,minute,t,here.hour,snowy,wet,city,newYear,cues.connected,traffic,
               dancing||(party.active()&&!party.onBreak()));
    cues.protectSky(cues.flyAt);
    const bool battle=eventDemo==giantsPreview||cues.giantsPass();
    const bool district=style.city;
    if(battle)style.city=false;
    bool storm=rainFx&&cues.choice!=6&&cues.choice!=7&&
       (condition=="lightning"||condition=="lightning-rainy");
    cityscape(p,anim,light,sun.azimuth,lunar.altitude,lunar.azimuth,phase,clouds,style.wind,
       style.windDir,simulated?85:cover,month,sun.peak,lunar.peak,0.f,storm);
    style.city=district;
    dial::curb(p,t/1000,t%1000,data.seconds);
    if(cues.choice==6||cues.choice==7)weatherFx(p,now,cues.choice==6?"rainy":"snowy",12.f,90.f);
    else if(rainFx)weatherFx(p,anim,condition,style.wind,style.windDir);
    if(guest())visitPreview(p,guest(),demoAge,crew.masks,true);
    cues.behind(p);
    if(eventDemo==catPreview)nyan::pass(p,demoAge,false);
    if(battle)p.opacity=duel.draw(p,now,eventDemo?demoAge:cues.liveAge,true,style.season?month:7,light);
    if(eventDemo==8)extra(p,0,demoAge,1,-1);
    if(eventDemo==9)extra(p,0,demoAge,0,std::min(100,int(demoAge/105)));
    if(coffee)party.prepare(p,crew,now,false,now-cues.choiceAt<8000);
    else if((!data.animate&&cues.choice!=8)||demo||cityDemo||eventDemo||(cues.choice&&cues.choice!=8))party.reset();
    else party.prepare(p,crew,now,dancing,cues.live==Schedule::Coffee);
    if(cues.flying)flight(p,now-cues.flyAt,cues.origin,cues.city,cues.paint,cues.right,false);
    const int originWidth=cues.flying?visits::cityWidth(cues.origin):0;
    const int afterTemp=dial::header(p,valid?here.day_of_month:0,here.month,here.day_of_week,
                                     data.temp,originWidth,visits::departureFade(now-cues.flyAt));
    if(cues.flying)flight(p,now-cues.flyAt,cues.origin,cues.city,cues.paint,cues.right,true,afterTemp);
    dial::colon(p,t/1000,t%1000);
    dial::digits(p,crew.masks);
    p.opacity=1.f;
    if(cues.live!=9)cues.show(p);
    if(guest())visitPreview(p,guest(),demoAge,crew.masks,false);
    if(city&&rare&&!cues.choice&&cues.perching(minute))
      visits::perch(p,now,minute,t,crew.masks,Schedule::deviceSeed());
    if(party.active())party.paint(p,crew);
    quad::installationSparks(p,crew,dt);
    crew.paint(p);
    if(cues.dinosaur())visits::stomp(p,int(cues.liveAge));
    else if(guest()==6)visits::stomp(p,int(demoAge));
    if(cityDemo)return "City preview";
    if(eventDemo)return "Event preview";
    if(cues.choice)return "Scene preview";
    if(cues.flying&&now-cues.flyAt<14000u)return "Flyover";
    if(party.active()&&!party.onBreak())return "Dance";
    return demo?(preview?"Preview":"Waiting for time"):"Clock";
  }
};
}
