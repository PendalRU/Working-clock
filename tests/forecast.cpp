#include "ForecastArt.hpp"
#include <cassert>
#include <cstring>
#include <string>
using namespace crew;
using namespace crew::forecast;

struct LocalHour { int hour,day_of_week; };
static LocalHour localHour(time_t epoch){
  tm t{};
  localtime_r(&epoch,&t);
  return {t.tm_hour,t.tm_wday+1};
}

static int when(int day,int hour,int min=0,int month=12){
  tm t{};
  t.tm_year=126;t.tm_mon=month-1;t.tm_mday=day;t.tm_hour=hour;t.tm_min=min;t.tm_isdst=-1;
  return int(mktime(&t)/60);
}
static std::string points(int stamp){
  std::string wire="v1|";
  int count=0;
  for(int m=stamp+1;m<=stamp+2880 && count<6;++m){
    if(m%60)continue;
    time_t epoch=m*60LL;
    tm local{};
    localtime_r(&epoch,&local);
    int h=local.tm_hour;
    if(h==8 || h==14 || h==20){
      if(count++)wire+=";";
      wire+=std::to_string(m)+(h==8?",partlycloudy,-125":h==14?",sunny,248":",clear-night,0");
    }
  }
  return wire;
}

int main(){
  setenv("TZ","Europe/Berlin",1);tzset();
  for(auto start:{when(28,20,0,3),when(24,20,0,10),when(31,20)}){
    Feed feed;
    for(int t=start;t<start+1440;t+=15){
      assert(feed.receive(t,points(t),60LL*t));
      for(int delta:{0,14}){
        time_t epoch=(t+delta)*60LL;
        const Page& p=feed.page(epoch,localHour,52,13);
        assert(p.any);
        tm local{};
        localtime_r(&epoch,&local);
        int h=local.tm_hour;
        int previous=0;
        for(const auto& col:p.cols){
          assert(col.sample.condition && col.sample.minute>epoch/60 && col.sample.minute>previous);
          int target=h<8?8:h<14?14:h<20?20:8;
          assert(col.hour==target);
          assert(col.day==(local.tm_wday+(col.hour<=local.tm_hour))%7);
          h=col.hour;
          previous=col.sample.minute;
        }
      }
    }
  }
  Feed feed;
  const int stamp=when(29,19,59);
  const auto wire=points(stamp);
  assert(!feed.page(stamp*60LL,localHour).any);
  assert(feed.receive(stamp,wire,stamp*60LL));
  char out[128];
  feed.page(stamp*60LL,localHour).summary(out,sizeof(out));
  assert(!strcmp(out,"TUE 20 clear-night 0.0 / WED 08 partlycloudy -12.5 / WED 14 sunny 24.8"));
  auto tomorrow=feed.page((stamp+1)*60LL,localHour);
  tomorrow.summary(out,sizeof(out));
  assert(!strcmp(out,"WED 08 partlycloudy -12.5 / WED 14 sunny 24.8 / WED 20 clear-night 0.0"));
  assert(tomorrow.cols[2].night && !tomorrow.cols[1].night);
  auto prefix="v1|"+std::to_string(stamp+1)+",";
  for(auto suffix:{"","unknown,90","sunny,901","sunny,-901","sunny,nan","sunny,100;",
                   "rainy,10;,cloudy,-1","rainy,1.0","snowy,32,12","snowy,9999999999"})
    assert(!feed.receive(stamp,prefix+suffix,stamp*60LL));
  assert(!feed.receive(stamp-1,wire,stamp*60LL));
  assert(!feed.receive(stamp+3,points(stamp+3),stamp*60LL));
  assert(!feed.receive(stamp,wire+";"+wire.substr(3),stamp*60LL));
  assert(!feed.receive(stamp,wire.substr(0,wire.find(';'))+";"+wire.substr(3),stamp*60LL));
  assert(!feed.receive(stamp,"v1|",stamp*60LL));
  assert(!feed.receive(stamp,"v0|sunny",stamp*60LL));
  assert(feed.page((stamp+89)*60LL,localHour).any);
  assert(!feed.page((stamp+90)*60LL,localHour).any);
  Feed partial;
  assert(partial.receive(stamp,prefix+"rainy,81",stamp*60LL));
  auto incomplete=partial.page(stamp*60LL,localHour);
  incomplete.summary(out,sizeof(out));
  assert(!strcmp(out,"TUE 20 rainy 8.1 / WED 08 -- / WED 14 --"));
  assert(!partial.page((stamp+1)*60LL,localHour).any);
  // Embedded libc stays at UTC while the clock displays Central European time.
  setenv("TZ","UTC",1);tzset();
  auto central=[](time_t t){return localHour(t+3600);};
  feed.page((stamp+2)*60LL,central).summary(out,sizeof(out));
  assert(!strcmp(out,"WED 08 partlycloudy -12.5 / WED 14 sunny 24.8 / WED 20 clear-night 0.0"));
  Canvas a,b;
  draw(a,500,"rainy",3,24,{});
  glance::outside(b,500,"rainy",3,24);
  assert(!memcmp(a.pixels,b.pixels,sizeof(a.pixels)));
  for(const Page& sample:{tomorrow,incomplete}){
    for(float temp:{NAN,-90.f,-8.f,0.f,9.f,11.f,90.f}){
      draw(a,0,"rainy",temp,125,sample);
      for(int ms=0;ms<6000;ms+=50){
        draw(b,ms,"rainy",temp,125,sample);
        for(int i=0;i<4096;++i)if(a.pixels[i]!=b.pixels[i]){
          int x=i%64,y=i/64;
          assert((x>=3 && x<27 && y<20) ||
                 (x>=2 && x<61 && (x-2)%21<17 && y>=41 && y<=54));
        }
      }
    }
  }
  puts("Forecast: three upcoming local hours, both DST changes, New Year, partial and stale data, static labels OK");
}
