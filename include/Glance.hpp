#pragma once
#include <ctime>
#include "Alarm.hpp"
#include "AirReport.hpp"
#include "WeatherFeed.hpp"

namespace crew::glance {
// Check both sides of the repeated DST hour. The actual alarm only fires
// on a matching wall minute and can fire at most once per civil day.
inline int next(time_t now,int target,int repeat,uint32_t last) {
  tm today{};
  if(!localtime_r(&now,&today))return -1;
  for(int n=0;n<=7;++n){
    if(!Alarm::due(repeat,(today.tm_wday+n)%7))continue;
    int earliest=-1;
    for(int dst:{0,1}){
      tm t=today;
      t.tm_mday+=n;t.tm_hour=target/60;t.tm_min=target%60;t.tm_sec=0;
      t.tm_isdst=dst;
      time_t then=mktime(&t);
      if(then<=now || then==time_t(-1))continue;
      tm actual{};
      if(!localtime_r(&then,&actual) || actual.tm_wday!=(today.tm_wday+n)%7 ||
         actual.tm_hour*60+actual.tm_min!=target)continue;
      uint32_t day=((actual.tm_year-124)*13+actual.tm_mon+1)*32+actual.tm_mday;
      if(day*1440u+target+1==last)continue;
      int delta=int((then-now+59)/60);
      if(earliest<0 || delta<earliest)earliest=delta;
    }
    if(earliest>=0)return earliest;
  }
  return -1;
}
inline void digits(Canvas& c,int minute,int y,int scale,Ink color,bool countdown=false){
  int hours=minute<0?-1:minute/60;
  int width=(hours>=100?3:2);
  int left=32-((width+2)*6+2)*scale/2;
  air_art::number(c,hours,left,y,width,color,scale);
  int cx=left+width*6*scale;
  for(int h:{2,4})c.box(cx,y+h*scale,scale,scale,countdown?0x62caba:color);
  air_art::number(c,minute<0?-1:minute%60,cx+3*scale,y,2,color,scale);
}
inline void alarm(Canvas& c,uint32_t elapsed,time_t now,int target,int repeat,
                  uint32_t last,bool enabled,int snooze) {
  for(auto& p:c.pixels)p=0;
  notice_art::Scene s{c,elapsed};
  s.title(snooze>=0?"SNOOZED":"NEXT ALARM",0xbce8ff,3);
  if(!enabled){
    s.title("OFF",0xffb54a,45);
    s.disc(31,27,11,0x597698);s.disc(31,27,9,0x112345);
    c.box(31,21,1,7,0xaadfff);c.box(31,27,6,1,0xaadfff);
    for(int i=-10;i<=10;++i)c.box(31+i,27-i,2,2,0xff7750);
    return;
  }
  int remaining=snooze;
  if(snooze<0){
    static time_t seen=0;
    static int schedule=-1,days=-1,result=-1;
    static uint32_t prior=0;
    if(seen!=now||schedule!=target||days!=repeat||last!=prior){
      result=next(now,target,repeat,last);
      seen=now;schedule=target;days=repeat;prior=last;
    }
    remaining=result;
  }else{
    time_t when=now+snooze;tm t{};
    remaining=(snooze+59)/60;
    if(localtime_r(&when,&t))target=t.tm_hour*60+t.tm_min;
  }
  digits(c,target,15,2,0xffc14c);
  s.title("IN",0x6bb3cc,35);
  digits(c,remaining,46,remaining>=6000?1:2,0x64edc2,true);
}
struct Sample {
  float value=NAN;
  uint32_t when=0;
  void set(float v,uint32_t ms){value=v;when=ms;}
  int get(uint32_t now,bool online,int scale,uint32_t life,int fallback=-1){
    if(now-when>=life)value=NAN;
    if(!online||!std::isfinite(value)||fabsf(value)>50000)return fallback;
    return int(lroundf(value*scale));
  }
};
inline Sample co2,temperature,rh;
inline void outside(Canvas& c,uint32_t ms,std::string_view condition,float temp,float wind){
  for(auto& p:c.pixels)p=0;
  notice_art::Scene s{c,ms};
  auto w=fromCondition(condition);
  bool rain=w==Weather::Rain||w==Weather::Downpour||w==Weather::Lightning||w==Weather::Sleet;
  bool snow=w==Weather::Snow||w==Weather::Sleet;
  bool clear=condition=="clear-night"||condition=="sunny";
  bool data=!condition.empty()&&condition!="unknown"&&condition!="unavailable";
  bool overcast=!clear&&condition!="partlycloudy";
  const char* text=!data?"NO DATA":snow?"SNOW":rain?"RAIN":w==Weather::DryStorm?"STORM":
      w==Weather::Fog?"FOG":clear?"CLEAR":condition=="partlycloudy"?"PARTLY":
      condition=="windy"?"WINDY":condition=="hail"?"HAIL":condition=="cloudy"?"CLOUDY":"OUTSIDE";
  s.title(text,0xb9e8ff,2);
  if(!data)return;
  int x=clear?31:23;
  if(!overcast){
    if(condition=="clear-night"){
      s.disc(x,22,8,0xdef7ff);s.disc(x+3,19,7,0);s.spark(43,18,0xffdf8f,140);
    }else{
      for(int i=0;i<8;++i){
        float a=i*.785398f+.00036f*ms;
        s.rect(x+int(10*cosf(a)),21+int(10*sinf(a)),2,2,0xff9711);
      }
      s.disc(x,22,7,0xffc32b);s.disc(x-1,21,5,0xffe055);
    }
  }
  if(!clear){
    int cx=(overcast?31:37)+s.ir(2*s.wave(4600));
    s.disc(cx-8,20,5,0x92bde7);s.disc(cx+1,19,7,0xc3e6fb);s.disc(cx+9,21,4,0xa1cdee);
    s.rect(cx-8,20,18,6,0x92bde7);
    if(w==Weather::Fog)for(int j=0;j<2;++j)s.rect(cx-11+3*j,28+3*j,18,1,0xbce9ff);
    if(rain||snow)for(int i=0;i<5;++i){
      int dy=(ms/125+i*2)%6;
      s.rect(cx-8+i*4-dy/3,27+dy,snow?2:1,2,snow?0xf9fcff:0x45b2fd);
    }
  }
  using air_art::glyph;
  int val=temp>=-90&&temp<=90?int(lroundf(temp)):-999;
  int count=abs(val)>=10?2:1;
  int dx=32-(count+(val<0&&val!=-999))*6-9;
  if(val<0&&val!=-999){glyph(c,dx,36,10,frost,2);dx+=12;}
  air_art::number(c,val==-999?-1:abs(val),dx,36,count,honey,2);
  int u=dx+count*12;
  c.box(u,36,4,4,frost);c.box(u+1,37,2,2,0);
  glyph(c,u+6,36,11,frost,2);
  for(int j=0;j<3;++j)s.rect(3,54+2*j,8+j*2,1,0x64c1d8);
  int k=wind>=0&&wind<999?int(lroundf(wind)):-1;
  int n=k<0||k>=100?3:k>=10?2:1;
  air_art::number(c,k,36-6*n,53,n,0x89e2fa);
  // km/h
  for(int j=0;j<7;++j){
    constexpr uint32_t mask[]={0x80004,0x80004,0xAC84E,0xC5545,0xA5525,0x95525,0x95525};
    (void)mask;
    c.dot(39,53+j,0x7fbbd8);c.dot(57,53+j,0x7fbbd8);
    c.dot(55-j/3,53+j,0x7fbbd8);
  }
  for(int j=0;j<3;++j){
    c.dot(40+j,57-j,0x7fbbd8);c.dot(40+j,57+j,0x7fbbd8);
  }
  for(int i:{45,48,51,60})c.box(i,56,1,4,0x7fbbd8);
  c.box(45,55,6,1,0x7fbbd8);c.box(58,55,3,1,0x7fbbd8);
}
} // namespace crew::glance
