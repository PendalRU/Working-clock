#pragma once
#include <ctime>
#include <cstdio>
#include <cstdlib>
#include <initializer_list>
#include <string_view>
#include "Horizon.hpp"

namespace crew::forecast {
// HA sends only the three local hours we can fit on the screen.
// Timestamps are UTC minutes so a DST change never moves a forecast.
struct Reading {
  int minute=0;
  const char* condition=nullptr;
  int tenths=0;
};
struct Column {
  Reading sample{};
  int day=0, hour=0;
  bool night=false;
  const char* weekday() const {
    constexpr const char* names[]={"SUN","MON","TUE","WED","THU","FRI","SAT"};
    return names[day];
  }
};
struct Page {
  Column cols[3]{};
  bool any=false, night=false;
  void summary(char* out,size_t size) const {
    if(!any){snprintf(out,size,"Waiting for forecast");return;}
    size_t pos=0;
    for(int i=0;i<3 && pos<size;++i){
      const Column& col=cols[i];
      char value[32]="--";
      if(col.sample.condition)
        snprintf(value,sizeof(value),"%s %.1f",col.sample.condition,col.sample.tenths/10.);
      int n=snprintf(out+pos,size-pos,"%s%s %02d %s",i?" / ":"",col.weekday(),col.hour,value);
      if(n<0)return;
      pos+=size_t(n);
    }
  }
};

struct Feed {
  static constexpr int expires=90;
  static constexpr int maxSlots=6;
  static constexpr int firstMinute=1735689600/60, lastMinute=4102444800LL/60;
  int issued=0;
  Reading samples[maxSlots]{};
  int cachedMinute=-1;
  Page cached{};

  static const char* known(std::string_view text){
    for(auto name:{"clear-night","sunny","partlycloudy","cloudy","fog","rainy","pouring",
                   "lightning-rainy","lightning","snowy","snowy-rainy","hail","windy",
                   "windy-variant","exceptional"})
      if(text==name)return name;
    return nullptr;
  }
  static bool number(std::string_view token,int& out){
    bool negative=!token.empty() && token[0]=='-';
    if(negative)token.remove_prefix(1);
    if(token.empty() || token.size()>8)return false;
    int n=0;
    for(char ch:token){
      if(ch<'0' || ch>'9')return false;
      n=n*10+(ch-'0');
    }
    out=negative?-n:n;
    return true;
  }
  // Accept a complete, bounded update or keep the last valid set intact.
  // Never retain references into a temporary ESPHome action argument.
  bool receive(int stamp,std::string_view wire,time_t now){
    const int64_t minute=now/60;
    if(stamp<firstMinute || stamp>=lastMinute || stamp<issued ||
       wire.size()>200 || wire.substr(0,3)!="v1|")return false;
    if(minute>=firstMinute && (stamp>minute+2 || minute-stamp>=expires))return false;
    wire.remove_prefix(3);
    Reading next[maxSlots]{};
    int count=0,last=stamp;
    for(;;){
      if(count>=maxSlots)return false;
      size_t end=wire.find(';');
      auto row=wire.substr(0,end);
      size_t a=row.find(','),b=row.rfind(',');
      if(a==b)return false;
      auto& item=next[count++];
      if(!number(row.substr(0,a),item.minute) || item.minute<=last ||
         item.minute>stamp+48*60 || item.minute%60 ||
         !number(row.substr(b+1),item.tenths) || abs(item.tenths)>900)return false;
      item.condition=known(row.substr(a+1,b-a-1));
      if(!item.condition)return false;
      last=item.minute;
      if(end==std::string_view::npos)break;
      wire.remove_prefix(end+1);
    }
    for(int i=0;i<maxSlots;++i)samples[i]=next[i];
    issued=stamp;
    cachedMinute=-1;
    return true;
  }

  static bool dark(time_t epoch,int hour,float lat,float lon){
    const auto sky=Horizon::at(epoch,lat,lon);
    return sky.valid?sky.sun.altitude<-.83f:(hour>=20 || hour<7);
  }
  template<class Local>
  const Page& page(time_t now,Local local,float lat=NAN,float lon=NAN){
    // Recalculate on minute boundaries and on delivery, never per LED frame.
    int minute=int(now/60);
    if(minute==cachedMinute)return cached;
    cachedMinute=minute;
    cached={};
    if(!issued || minute<issued-2 || minute-issued>=expires)return cached;
    // ESPHome's timezone is independent of libc. Walk actual UTC hours
    // through the face's local clock so DST gaps and repeats stay aligned.
    cached.night=dark(now,local(now).hour,lat,lon);
    int column=0;
    for(int offset=1;offset<=26;++offset){
      time_t epoch=(now/3600+offset)*3600;
      auto target=local(epoch);
      int hour=target.hour;
      if(hour!=8 && hour!=14 && hour!=20)continue;
      if(target.day_of_week<1 || target.day_of_week>7)break;
      auto& out=cached.cols[column++];
      out.day=target.day_of_week-1;
      out.hour=hour;
      for(const auto& item:samples)if(item.minute==epoch/60){
        out.sample=item;
        out.night=dark(epoch,hour,lat,lon);
        cached.any=true;
        break;
      }
      if(column==3)return cached;
    }
    cached={};
    return cached;
  }
};
inline Feed feed;
} // namespace crew::forecast
