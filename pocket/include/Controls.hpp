#pragma once
#include "Notices.hpp"
#include "Nyan.hpp"
#include "Giants.hpp"
#include <algorithm>
#include <cmath>

namespace pixel {
struct Controls {
  static constexpr int catPreview=10,giantsPreview=11;
  bool celestial=true,season=true,traffic=true,rare=true,windows=true,lamps=true;
  bool van=true,truck=true,fireworks=true,dance=true,lively=true,alerts=true;
  float tints[6]={167.f/255,223.f/255,248.f/255,1,190.f/255,86.f/255};
  int effect=0,baseEffect=0,cityDemo=0,eventDemo=0,alertSeconds=12;
  bool musicOn=false;
  uint32_t musicAt=0,effectAt=0,demoAt=0;
  static bool nightTime(int now,int start,int end){
    return now>=0&&now<1440&&start>=0&&start<1440&&end>=0&&end<1440&&
        (start>end ? now>=start||now<end : now>=start&&now<end);
  }
  uint32_t tint(int n)const{
    uint32_t c=0;
    for(int i=n;i<n+3;++i)c=(c<<8)|std::clamp(int(lroundf(255*tints[i])),0,255);
    return c;
  }
  void skyEffect(int mode,uint32_t now){
    effect=mode;effectAt=now;
    if(mode<4)baseEffect=mode;
  }
  void music(int mode,uint32_t now){
    musicOn=mode==1;musicAt=now;
  }
  int guest()const{
    constexpr int actors[]={0,2,3,4,5,6,0,0,0,0,0,0,0,1};
    constexpr int extras[]={0,9,7,8,10};
    return cityDemo>0?actors[cityDemo]:eventDemo<5?extras[eventDemo]:0;
  }
  void expire(uint32_t now){
    if(effect>=4&&now-effectAt>=30000)effect=baseEffect;
    if(musicOn&&now-musicAt>=12000)musicOn=false;
    constexpr int citySec[]={0,6,8,11,9,8,10,10,10,10,10,7,0,12};
    constexpr uint32_t extraMs[]={0,20000,3000,7000,8000,26000,26000,26000,12000,12000,nyan::duration,giants::duration};
    static_assert(sizeof(extraMs)/sizeof(extraMs[0])==giantsPreview+1);
    if(cityDemo && now-demoAt>=1000u*citySec[cityDemo])cityDemo=0;
    if(eventDemo && now-demoAt>=extraMs[eventDemo])eventDemo=0;
  }
};
}
