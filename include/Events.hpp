#pragma once
#include "CityLife.hpp"
#include "StreetEvents.hpp"

namespace crew::events {

// Values 1..6 share the street renderer's numbering. Previews never write
// to the actual service state, download progress or weather measurements.
enum Preview : uint8_t { Live, Tool, Boss, Rescue, Truck, Robot, Balloon, Star, Shower, Wind, BarIn, BarOut, Coffee, Nyan, Giants };
static_assert(int(Street::Tool)==Tool && int(Street::Boss)==Boss && int(Street::Rescue)==Rescue &&
              int(Street::Truck)==Truck && int(Street::Robot)==Robot && int(Street::Balloon)==Balloon);

inline int lean(float speed,float bearing) {
  if(!(speed>=30.f && bearing>=0 && bearing<=360))return 0;
  return sky::CloudBank::target(speed,bearing)<0?1:-1;
}

struct Sparks {
  int age=-1;
  bool shower=false;
  uint32_t seed=0;
  static constexpr int singleMs=1510, showerMs=7100;

  // A falling head illuminates a short tapering trail. Compute coverage
  // on the native grid so slow motion does not blink at pixel boundaries.
  void draw(Canvas& c)const {
    if(age<0 || age>=(shower?showerMs:singleMs))return;
    sky::Layer layer(c);
    int sign=(seed&1)?1:-1;
    for(int i=0;i<(shower?11:1);++i){
      uint32_t h=city::hash(seed+137*i);
      int t=age-i*540-(i?int((h>>16)%210):0);
      if(t<0 || t>=singleMs)continue;
      float u=t/float(singleMs);
      float sx=shower?float(4+(h%45)):13.f;
      float head=34.f*u;
      float fade=progress(t,0,180)*(1-progress(t,1080,singleMs));
      Ink color=i%3==1?0xffbe6a:i%3==2?0xa9aaff:0x68ceff;
      for(int y=11;y<=43;++y){
        float behind=head-(y-11);
        if(behind < -1.f || behind>=11.f)continue;
        float px=sx+(y-11)*(1.02f+.08f*((h>>8)%4));
        if(sign<0)px=63-px;
        int x=int(floorf(px)), frac=int((px-x)*256);
        float a=behind<0?1.f+behind:1.f-fmaxf(0,behind-1.f)/10.f;
        int alpha=int(256*fade*a*(.55f+.45f*a));
        if(alpha<10)continue;
        // Hold the core on its nearest LED. Even a half-column alignment
        // should leave a bright point at the head of the streak.
        if(behind<1.6f)frac=frac<128?frac/3:256-(256-frac)/3;
        Ink shade=Canvas::blend(color,0xfffcde,1.f-progress(int(behind*100),50,360));
        layer.span(x,y,0,shade,frac,alpha);
        layer.span(x+1,y,shade,0,frac,alpha);
        if(behind>=0 && behind<1.6f){
          for(int dx:{-1,1})layer.span(x+(frac>=128)+dx,y,0,color,0,alpha/3);
        }
      }
    }
  }
};

inline Street visitor(uint32_t day,int minute) {
  // Wall time prevents a DST offset change from doubling a daytime visit.
  const uint32_t seed=city::hash(day);
  if(minute==10*60+int((seed>>9)%100))return Street::Balloon;
  if(minute==13*60+int((seed>>17)%90))return Street::Robot;
  if(minute>=8*60 && minute<20*60 &&
      minute%180==int(city::hash(day*8+minute/180)%180))return Street::Tool;
  return Street::None;
}

inline Sparks nightSky(uint32_t day,int minute,int t){
  uint32_t seed=city::hash(day+407);
  bool shower=day%2==0 && minute==23*60+int(seed%60);
  uint32_t k=city::hash(day*32+minute/45);
  if(!shower && minute%45!=int(k%45))return {};
  return {t-8300-int((k>>10)%30000),shower,k};
}

struct Report {
  uint32_t last=0, completed=0;
  int down=-1, percent=-1;
  bool connected=false;
  void receive(int outages,int load,uint32_t now) {
    if(outages < -1 || outages>7 || load < -1 || load>100)return;
    if(load==100 && percent!=100)completed=now;
    down=outages;
    percent=load;
    last=now;
    connected=true;
  }
  void expire(uint32_t now) {
    if(connected && now-last>=100000u)*this={};
  }
  bool loading(uint32_t now)const {
    return percent>=0 && (percent!=100 || now-completed<4000u);
  }
  void summary(char *out,size_t size,uint32_t now){
    expire(now);
    if(!connected){snprintf(out,size,"Waiting for server");return;}
    char services[32];
    if(down>0)snprintf(services,sizeof(services),"%d offline",down);
    else snprintf(services,sizeof(services),"%s",down<0?"Health unknown":"Services OK");
    if(percent<0)snprintf(out,size,"%s",services);
    else snprintf(out,size,"%s / Download %d%%",services,percent);
  }
};

struct Frame {
  Street kind=Street::None;
  int age=0, percent=0;
  Sparks sparks{};
  int vanAge=-1, truckAge=-1;
  uint32_t beacon=0;
  // Compose in the order scenery, parked vehicles, ladders, crew. No
  // frame-sized copy or transparency mask is needed for the foreground.
  void paintBack(Canvas& c)const {
    if(vanAge>=0)drawVan(c,vanAge,beacon);
    if(truckAge>=0)drawTruck(c,truckAge,percent);
    if(kind==Street::Boss)drawStreet(c,kind,age);
  }
  void paint(Canvas& c)const {
    if(kind==Street::Tool || kind==Street::Robot || kind==Street::Balloon)
      drawStreet(c,kind,age);
    sparks.draw(c);
  }
};

// A position in the two-second approach, independent of the minute and
// the length of the job. Reversing mid-trip follows the same path back.
struct Parking {
  uint32_t last=0;
  int position=0;
  bool active=false;
  int advance(Street kind,uint32_t now,bool wanted) {
    int step=active?int(std::min<uint32_t>(2000,now-last)):0;
    last=now;
    position=std::max(0,std::min(2000,position+(wanted?step:-step)));
    active=wanted || position>0;
    if(!active)return -1;
    return wanted?position:length(kind)-position;
  }
};

inline int inspectionHour(uint32_t day) {
  // Every full hour in this range changes at least three digits.
  // 19:59 -> 20:00 changes all four.
  return day%3==0 ? 16+int(city::hash(day)%5) : -1;
}

struct Slot {
  int local;
  uint32_t day;
  int inspection;
  int closing=46500;
  Slot(uint32_t minute,int t,const View& face,bool rare,bool quiet)
    :local(60*face.live.hour+face.live.minute),day((minute+720-local)/1440),inspection(-1){
    if(!rare || quiet || !face.hour || !face.minute)return;
    int hour=inspectionHour(day);
    if(hour<0)return;
    if(local==hour*60-1)closing=42000;
    // Reserve the road two seconds before the car enters at :59:44.
    // Use the display's local clock on both sides of the hour boundary.
    int ms=(local-hour*60)*60000+t+16000;
    if(ms>=-2000 && ms<length(Street::Boss))inspection=ms+2000;
  }
};

struct Interlude {
  city::Frame street{};
  Frame event{};
  int snowMs=-1;
};

struct Director {
  Report report{};
  Preview preview=Live;
  uint32_t previewAt=0;
  Street active=Street::None;
  uint32_t reservedMinute=0, started=0;
  Parking rescue{}, freight{};
  int boxes=0;
  // Only admit a vignette at its entrance. Once admitted, weather and
  // status updates cannot displace it partway across the street.
  uint32_t slotMinute=UINT32_MAX;
  city::Scene moving=city::Live;
  bool meteor=false;
  int meltAt=0;
  static constexpr int jobPreviewMs=31000;
  static constexpr bool jobPreview(Preview scene){
    return scene==Boss || scene==Truck || scene==Rescue;
  }
  bool blocked(uint32_t minute,int t,const View& face,bool rare,bool van,bool truck,bool quiet) const {
    if(reservedMinute==minute || rescue.active || freight.active ||
       (van && report.down>0) || (truck && report.percent>=0))return true;
    Slot slot(minute,t,face,rare,quiet);
    return slot.inspection>=0 || (rare && !quiet && t<7500 && visitor(slot.day,slot.local)!=Street::None);
  }
  void test(size_t index,uint32_t now) {
    preview=index<=Giants?Preview(index):Live;
    previewAt=now;
    active=Street::None;
  }
  void update(uint32_t now,bool blocked) {
    report.expire(now);
    if(blocked){preview=Live;active=Street::None;slotMinute=UINT32_MAX;return;}
    if(preview==Live)return;
    int duration=preview==Giants?20560:preview==Nyan?10000:preview==Coffee?38000:jobPreview(preview)?jobPreviewMs:preview==Wind?demoLength:
      preview==Star?3000:preview==Shower?Sparks::showerMs:preview>=BarIn?15000:length(Street(preview));
    if(now-previewAt>=uint32_t(duration))preview=Live;
  }
  // Replay real routes with a fixed date seed. Keep today's header and
  // never alter the wall clock, display settings or the live status feed.
  void previewClock(View& face,uint32_t now,const Clock* date)const {
    int age=int(now-previewAt);
    if(preview>=BarIn){
      int minute=preview==BarIn?12*60+6:10*60+59;
      face.drops=face.lively=true;
      face.rainGear=false;
      if(!face.minute)face.minute=View{}.minute;
      realTime(face,minute*60-9+age/1000,age%1000,true,[](int64_t sec){
        return Clock{int(sec/3600%24),int(sec/60%60),int(sec%60),30,12,3};
      });
      face.demo=true;
      if(date){face.live.day=date->day;face.live.month=date->month;face.live.dow=date->dow;}
    }else{
      // Start the car at :59:44, before the crew. The job ends at :00:00.
      demo(face,age-(jobPreview(preview)?16000-turn-1600:0),date);
    }
  }
  Frame example(uint32_t now)const {
    int t=int(now-previewAt);
    if(preview==Star || preview==Shower)
      return {Street::None,0,0,{t-(preview==Star?500:0),preview==Shower,4819}};
    if(preview==Truck || preview==Rescue){
      Street kind=Street(preview);
      Frame sample{kind,t,mix(0,100,progress(t,2000,27000))};
      int age=t<jobPreviewMs-2000?std::min(t,2000):length(kind)-(jobPreviewMs-t);
      if(preview==Rescue){sample.vanAge=age;sample.beacon=uint32_t(t);}
      else sample.truckAge=age;
      return sample;
    }
    if(preview>=Tool && preview<=Balloon)return {Street(preview),t};
    return {};
  }

  Frame schedule(uint32_t now,uint32_t minute,int t,const View& face,bool free,bool clearRoad,
                 bool rare,bool van,bool truck,bool quiet,bool crossing=false) {
    if(preview!=Live)return example(now);
    if(!free){active=Street::None;return {};}
    report.expire(now);
    Slot slot(minute,t,face,rare,quiet);
    if(minute!=reservedMinute || now-started>=uint32_t(length(active)) || !rare || quiet)
      active=Street::None;

    Frame f;
    bool inspection=slot.inspection>=0;
    bool walking=crossing || active==Street::Tool || active==Street::Robot;
    if(report.percent>=0)boxes=report.percent;
    f.percent=boxes;
    f.beacon=now;
    f.vanAge=rescue.advance(Street::Rescue,now,!walking && van && report.down>0);
    f.truckAge=freight.advance(Street::Truck,now,!walking && truck && report.loading(now));
    bool parked=rescue.active || freight.active;
    if(inspection || parked)reservedMinute=minute;
    if(inspection){
      if(slot.inspection>=2000){f.kind=Street::Boss;f.age=slot.inspection-2000;}
      return f;
    }

    // Only the pedestrian vignettes require the street to be free of workers.
    // Never cut an arriving or departing vehicle at the minute boundary.
    if(t<6500 || t>=46500 || face.phase>=0){active=Street::None;return f;}
    if(active==Street::None && clearRoad && rare && !quiet && t<7500){
      Street choice=visitor(slot.day,slot.local);
      if(choice!=Street::None && (!parked || choice==Street::Balloon)){
        active=choice;
        reservedMinute=minute;
        started=now;
      }
    }
    if(active!=Street::None){f.kind=active;f.age=int(now-started);}
    return f;
  }

  Interlude interlude(city::Life& life,uint32_t now,uint32_t minute,int t,const View& face,
                      bool free,bool traffic,bool rare,bool flights,bool van,bool truck,bool quiet){
    Interlude out;
    auto candidate=life.schedule(now,minute,t,free || life.preview!=city::Live,
                                 traffic,rare,flights,quiet,false);
    if(!free || slotMinute!=minute){
      moving=city::Live;
      meteor=false;
      meltAt=0;
      slotMinute=free?minute:UINT32_MAX;
    }
    if(!free){
      out.street=candidate;
      out.event=schedule(now,minute,t,face,false,false,rare,van,truck,quiet);
      return out;
    }
    Slot slot(minute,t,face,rare,quiet);
    const bool reserved=blocked(minute,t,face,rare,van,truck,quiet);
    // Keep the entire build and melt inside the free interval. On a
    // weather change or a new parking request, let the builder leave
    // before bringing forward the 2.6 s melt animation.
    constexpr int entrance=250;
    if(face.snowy && !reserved && face.phase<0 && t>=5000 && t<5000+entrance)
      meltAt=slot.closing-2600;
    if(meltAt){
      if(!face.snowy || reserved)meltAt=std::min(meltAt,std::max(t,15500));
      if(t>=meltAt+2600)meltAt=0;
      else out.snowMs=t<meltAt?t:45900+t-meltAt;
    }
    bool clear=!reserved && !meltAt && face.phase<0 && !life.flying;
    if(candidate.scene==city::Live || (candidate.scene!=moving &&
       (!clear || meteor || face.snowy || candidate.age>=entrance ||
        t-candidate.age+city::length(candidate.scene)>slot.closing))){
      moving=city::Live;
    }else{
      out.street=candidate;
      moving=candidate.scene;
    }
    const auto sparks=nightSky(slot.day,slot.local,t);
    const int duration=sparks.shower?Sparks::showerMs:Sparks::singleMs;
    meteor=rare && sparks.age>=0 && sparks.age<duration &&
           (meteor || (clear && moving==city::Live && face.horizon.sun.altitude<=-4 &&
                       sparks.age<entrance && t-sparks.age+duration<=slot.closing));
    const bool crossing=moving!=city::Live || meltAt || meteor;
    out.event=schedule(now,minute,t,face,true,!crossing && !life.flying,
                       rare,van,truck,quiet,crossing);
    if(meteor)out.event.sparks=sparks;
    return out;
  }
};
inline Director director;
} // namespace crew::events
