#pragma once
#include "Events.hpp"
#include "Panorama.hpp"
#include "Nyan.hpp"
#include "Schedule.hpp"
#include "QuadParty.hpp"
#include "QuadSparks.hpp"
#include "QuadFlight.hpp"

namespace quad {

struct Inputs {
  uint32_t now=0,minute=0,demoMs=0;
  int t=0; // milliseconds into the local minute
  crew::Clock neighbour{-1}; // next minute on approach, previous on departure
  bool valid=true,animate=true,traffic=true,rare=true,van=true,truck=true,flights=true;
  bool dancing=false,fireworks=false,night=false,snoozing=false,clouds=true;
  float wind=0,bearing=NAN,cover=0,darkSky=0;
  crew::Weather weather=crew::Weather::Clear;
};

// Keep the central 128 columns of the original artwork, at one LED per
// pixel. The side wings remain available for offscreen entrances and exits.
struct Face {
  using Panel=pixel::Panel;
  static constexpr int left=16, width=128, extra=8, title=14;
  static constexpr uint32_t demoLength=29000;
  pixel::Schedule cues;
  pixel::Party party;
  pixel::giants::Player duel;
  uint32_t sky[extra*width]{};
  int shakeX=0,shakeY=0;

  bool active()const{return party.active()&&!party.onBreak();}
  void reset(){
    party.reset();
    cues=pixel::Schedule{};
    shakeX=shakeY=0;
  }
  uint32_t at(const Panel& p,int x,int y)const{
    x=std::clamp(x+shakeX,0,width-1);
    y+=shakeY;
    if(y<0||y>=128)return 0;
    if(y<title)return p.at(x+left,y);
    if(y<title+extra)return sky[(y%extra)*width+x];
    return p.at(x+left,y-extra);
  }

  // Insert the eight upper sky rows before painting the calendar. Treat
  // that same buffer as a ring so rows displaced below the title survive
  // without another framebuffer. Each sky pixel appears exactly once.
  void calendar(Panel& p,const crew::View& v,bool valid,const char* from,uint32_t age){
    using namespace pixel;
    for(int y=0;y<title;++y){
      auto *row=p.pixels+y*160+left;
      std::swap_ranges(row,row+width,sky+(y%extra)*width);
    }
    if(!valid){dial::word(p,"DEMO",left+41,dial::gold);return;}
    static constexpr const char* days[]={"SUN","MON","TUE","WED","THU","FRI","SAT"};
    const auto& d=v.live;
    char buf[16];
    if(v.outsideTemp>=-90&&v.outsideTemp<=90)
      snprintf(buf,sizeof(buf),"%do",int(lroundf(v.outsideTemp)));
    else strcpy(buf,"--o");
    const int n=int(strlen(buf));
    if(n==4){
      // -10 ... -90 need a narrow sign and a one-column digit gap.
      p.box(left,6,5,2,dial::gold);
      char digit[]={buf[1],0};
      dial::word(p,digit,left+6,dial::gold);
      digit[0]=buf[2];dial::word(p,digit,left+17,dial::gold);
      dial::word(p,"o",left+28,dial::gold);
    }else dial::word(p,buf,left+2,dial::gold);
    const int w=from&&*from?visits::cityWidth(from):0;
    const float fade=w?visits::departureFade(age):0.f;
    dial::word(p,days[std::clamp(d.dow,0,6)],left+36,dial::cyan,w>56?1.f-fade:1.f);
    snprintf(buf,sizeof(buf),"%02u.%02u",unsigned(d.day)%100,unsigned(d.month)%100);
    dial::word(p,buf,left+74,dial::ice,1.f-fade);

    if(fade<=0)return;
    const int afterTemp=n==4?36:2+12*(n-1)+8;
    const int start=w<=56?72:afterTemp;
    const int room=width-start, label=left+start+(room-15)/2;
    for(int k=0;k<4;++k)for(int y=0;y<5;++y)for(int x=0;x<3;++x)
      if(sprites::fromText[k][y]&(4>>x))p.tint(label+4*k+x,y,0x66d4e8,fade);
    const float offset=w<=room?(room-w)/2:(room-w)*visits::ease((int(age)-1500)/11000.f);
    visits::cityName(p,from,left+start+offset,7,left+start,fade);
  }

  static void curb(Panel& p,int t,bool enabled){
    // Reuse the colon and stone colours. Retain the first and last column
    // of every capstone, giving all sixty identical widths on the square.
    pixel::dial::curb(p,t/1000,t%1000,enabled);
    for(int y=116;y<120;++y){
      auto *row=p.pixels+y*160;
      uint32_t stones[120];
      for(int s=0;s<60;++s){
        stones[s*2]=row[s*160/60];
        stones[s*2+1]=row[(s+1)*160/60-1];
      }
      std::copy_n(stones,120,row+left+4);
      const auto edge=Panel::pack(y==116?0x517d94:y==118?0x365269:0x162a43);
      std::fill_n(row+left,4,edge);
      std::fill_n(row+left+124,4,edge);
    }
  }

  static std::string_view condition(crew::Weather weather){
    using W=crew::Weather;
    switch(weather){
      case W::Rain:return "rainy";
      case W::Downpour:return "pouring";
      case W::Snow:return "snowy";
      case W::Sleet:return "snowy-rainy";
      case W::Lightning:return "lightning-rainy";
      case W::DryStorm:return "lightning";
      case W::Fog:return "fog";
      default:return "";
    }
  }

  void backdrop(Panel& p,const crew::View& v,const Inputs& i,
                crew::city::Scene scene,crew::events::Preview event,uint32_t age,int clockMs=0){
    namespace c=crew::city;
    auto sun=v.horizon.sun,moon=v.horizon.moon;
    int month=v.live.month;
    float phase=v.moon;
    const bool gust=event==crew::events::Wind;
    const bool skyDemo=scene>=c::Sunrise&&scene<=c::Moonrise;
    const bool testing=scene!=c::Live||event!=crew::events::Live;
    if(scene==c::Spring)month=4;
    if(scene==c::Fall)month=10;
    if(skyDemo){
      const float f=age/float(c::length(scene));
      if(scene==c::Moonrise){
        sun.altitude=-16;phase=.6f;moon={30*f,85+65*f,36};
      }else{
        const bool rise=scene==c::Sunrise;
        sun={-6+25*(rise?f:1-f),rise?85+50*f:220+50*f,28};
        moon.altitude=-90;
      }
    }
    if(gust)sun.altitude=-14;
    auto& style=p.style;
    style.hours=v.hour;style.minutes=v.minute;
    style.lively=v.lively||gust||(event>=crew::events::BarIn&&event<=crew::events::Coffee);
    style.celestial=v.horizon.valid||skyDemo;
    style.season=v.trees||scene==c::Spring||scene==c::Fall;
    style.rain=v.rainGear&&!testing;
    style.lamps=v.lanterns||gust;
    style.night=sun.altitude<=-4;
    style.wind=gust?48:(std::isfinite(i.wind)?i.wind:0);
    style.windDir=gust?90:i.bearing;
    const auto ms=i.animate||testing||v.demo?i.now:0u;
    bool storm=!testing&&(i.weather==crew::Weather::Lightning||i.weather==crew::Weather::DryStorm);
    pixel::cityscape(p,ms,sun.altitude,sun.azimuth,moon.altitude,moon.azimuth,phase,
      i.clouds&&(!testing||skyDemo),style.wind,style.windDir,i.cover,month,sun.peak,moon.peak,i.darkSky,
      storm,{sky,left,width,extra});
    curb(p,clockMs,v.showSeconds);
    if(!testing)pixel::weatherFx(p,ms,condition(i.weather),style.wind,style.windDir,
                                {sky,left,width,extra});
    if(!v.gust&&!gust)style.wind=0; // no leaning when the weather mode disables wind
  }

  static void visitors(Panel& p,crew::city::Scene scene,crew::events::Preview event,
                       int age,const uint8_t* masks,bool behind){
    namespace c=crew::city;
    namespace e=crew::events;
    // Fit each native clip to the duration of its existing HA preview.
    if(scene>=c::Taxi&&scene<=c::Bike){
      const int kind=scene-c::Taxi;
      pixel::visitPreview(p,kind+2,age*pixel::visits::trafficMs(kind*256)/c::length(scene),masks,behind);
    }else if(scene==c::Birds)pixel::visitPreview(p,1,age*12000/c::length(scene),masks,behind);
    else if(scene==c::Saucer)pixel::visitPreview(p,5,age*8500/c::length(scene),masks,behind);
    else if(scene==c::Rex)pixel::visitPreview(p,6,age,masks,behind);
    if(!behind)return;
    switch(event){
      case e::Tool:pixel::extra(p,2,age*7000/e::length(e::Street::Tool),0,-1);break;
      case e::Robot:pixel::extra(p,3,age*9000/e::length(e::Street::Robot),0,-1);break;
      case e::Balloon:pixel::visitPreview(p,9,age*19400/e::length(e::Street::Balloon),masks,true);break;
      case e::Nyan:pixel::nyan::pass(p,age,false);break;
      case e::Star:pixel::visitPreview(p,7,std::max(0,age-500),masks,true);break;
      case e::Shower:pixel::visitPreview(p,8,age,masks,true);break;
      case e::Boss:pixel::extra(p,1,age,0,-1);break;
      case e::Rescue:pixel::extra(p,0,age,1,-1);break;
      case e::Truck:pixel::extra(p,0,age,0,std::clamp((age-2000)/250,0,100));break;
      default:break;
    }
  }

  void render(Panel& p,const crew::View& v,const Inputs& i){
    namespace c=crew::city;
    namespace e=crew::events;
    auto& life=c::life;
    auto& events=e::director;
    const auto scene=life.preview;
    const auto event=events.preview;
    const bool testing=scene!=c::Live||event!=e::Live;
    const int age=testing?int(i.now-(scene!=c::Live?life.previewAt:events.previewAt)):0;
    const bool drop=event==e::BarIn||event==e::BarOut;
    const bool coffee=event==e::Coffee;
    const bool demo=v.demo||!i.valid||coffee;
    const bool playing=i.animate&&!testing&&!demo;
    const bool city=playing&&!i.snoozing;
    if(!playing&&!coffee)party.reset();
    if(!city||!i.flights||i.night)life.flying=false;
    int current=v.live.hour*60+v.live.minute;
    int t=std::clamp(i.t,0,59999);
    if(demo){
      t=42000+int(i.demoMs%demoLength);
      if(events.jobPreview(event))t=45000+age;
      if(event==e::Wind)t=42000+int(age*demoLength/crew::demoLength);
      if(drop)t=(event==e::BarOut?56000:45000)+age;
      current=t>=60000?1260:1259;
      if(coffee){t=34000+age;current=1224+(t>=60000);}
      t%=60000;
    }
    const int clockMs=i.animate||demo?t:t/1000*1000+700;
    pixel::dial::Work work;
    const int dt=t>=42000?t-60000:t;
    if(drop){
      const bool out=event==e::BarOut;
      // These previews run for only 15 seconds. The outgoing carrier
      // stumbles after the minute rolls over, on the return trip.
      work.plan(out?1260:1261,out?1261:1262,dt,3);
      work.forceDrop(out);
    }else if((playing||demo)&&dt<pixel::dial::walkEndMs(current,v.lively)){
      int b=dt<0?current:(current+1439)%1440;
      int a=(b+1)%1440;
      if(!demo&&i.neighbour.hour>=0&&i.neighbour.hour*60+i.neighbour.minute!=(dt<0?a:b))
        a=b=current; // DST and other discontinuous local time changes
      work.plan(b,a,dt,coffee?1225u:pixel::Schedule::workKey(i.minute+(dt<0),demo),v.lively||event==e::Wind||coffee);
      if(!v.drops)for(auto& part:work.parts)part.noOtherDrops=true;
    }else work.plan(current,current,0,0);

    auto& status=events.report;
    if(status.connected){
      cues.status(status.down,status.percent,i.now);
      cues.finished=status.completed;
    }else cues.connected=false;
    cues.allowRare=i.rare&&!i.night;
    cues.showVan=i.van;cues.showTruck=i.truck;
    cues.flying=life.flying;
    cues.event(i.now,i.minute,t,v.live.hour,v.snowy,v.rainGear,city,i.fireworks,
               cues.connected,i.traffic&&!i.night,i.dancing||active());
    cues.protectSky(life.flightAt);
    const bool battle=event==e::Giants||cues.giantsPass();
    const bool district=p.style.city;
    if(battle)p.style.city=false;
    backdrop(p,v,i,scene,event,age,clockMs);
    p.style.city=district;
    if(battle)p.opacity=duel.draw(p,i.now,event==e::Giants?age:cues.liveAge,false,
                                  p.style.season?v.live.month:7,v.horizon.sun.altitude,sky);
    cues.behind(p);
    visitors(p,scene,event,age,work.masks,true);
    if(playing||coffee)party.prepare(p,work,i.now,i.dancing&&!coffee,
        coffee ? age<8000 : cues.live==pixel::Schedule::Coffee);
    const uint32_t flightAge=i.now-life.flightAt;
    if(life.flying)pixel::flight(p,flightAge,life.origin.name,life.destination.name,
                                 life.paintIndex,!life.leftward,false);
    pixel::dial::colon(p,clockMs/1000,clockMs%1000);
    pixel::dial::digits(p,work.masks);
    if(cues.live!=9)cues.show(p);
    visitors(p,scene,event,age,work.masks,false);
    if(city&&cues.allowRare&&!i.fireworks&&!i.dancing&&!party.active()&&cues.perching(i.minute))
      pixel::visits::perch(p,i.now,i.minute,t,work.masks,pixel::Schedule::deviceSeed());
    if(party.active())party.paint(p,work);
    installationSparks(p,work,dt);
    work.paint(p);
    if(i.snoozing&&!work.count)
      pixel::wide_detail::text(p,"ZZ",75,74,0xffcb65);
    const bool detailed=life.flying && flightAge<14000u && air::report.valid();
    const float fade=detailed?air::visibility(flightAge):0.f;
    // Keep the normal sky buffer rotation even while the calendar is hidden.
    const auto normalOpacity=p.opacity;
    p.opacity*=std::max(0.f,1.f-2*fade);
    calendar(p,v,i.valid,life.flying&&!detailed?life.origin.name:nullptr,flightAge);
    p.opacity=normalOpacity;
    if(fade>.5f){
      auto row=[&](int y){
        return y<title+extra ? sky+(y%extra)*width : p.pixels+(y-extra)*160+left;
      };
      air::draw(p,left,life.origin.name,flightAge,2*fade-1,air::report,row);
    }
    p.opacity=1.f;
    shakeX=shakeY=0;
    if(cues.dinosaur()||scene==c::Rex){
      crew::DinoSteps step(scene==c::Rex?age:int(cues.liveAge));
      if(step.contact()){
        if(step.elapsed<76)shakeY=-1;
        else shakeX=step.index&1?-1:1;
      }
    }
  }
};
} // namespace quad
