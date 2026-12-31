#pragma once
#include "Touch.hpp"
#include "Lcd.hpp"
#include "Scene.hpp"
#include "Raster.hpp"
#include "esp_timer.h"
#include <sys/time.h>
namespace pixel {
struct Unit:Scene {
  Lcd lcd;
  Touch touch;
  Raster raster;
  Panel panel;
  uint32_t last=0,count=0,since=0;
  int level=100;
  float lightScale=100;
  bool flip=false;
  bool displayOK=false,touchOK=false,active=false;
  static uint32_t ticks(){return uint32_t(esp_timer_get_time()/1000);}
  void begin(){
    displayOK=lcd.begin();touchOK=touch.begin();
    since=ticks();
  }
  void tryScene(int code){cancel();cues.choose(code,ticks());}
  void tryPreview(){cancel();cues.choose(0,ticks());preview=true;previewAt=ticks();request=checking=false;}
  void scan(){
    auto before=touch.taps;
    uint32_t now=ticks();
    bool twice=touch.poll(now);
    if(pixel::alarm.touch(now,touch.down,twice))return;
    if(!active)return;
    if(cues.choice==21){
      if(touch.taps!=before)noticeTap(now-cues.choiceAt,twice);
    }else if(twice&&touch.gestures)request=true;
  }
  float fps(){
    auto now=ticks();
    float result=count*1000.f/std::max<uint32_t>(1,now-since);
    since=now;count=0;
    return result;
  }
  bool due(bool show){
    scan();
    if(!displayOK)return false;
    if((!show||!level)&&!pixel::alarm.ringing()){
      if(active){dismiss();cancel();cues.choose(0,ticks());party.reset();}
      if(active){lcd.brightness(0);checking=preview=request=false;raster.invalidate();active=false;}
      return false;
    }
    if(active && !request && ticks()-last<49)return false;
    active=true;
    last=ticks();return true;
  }
  template<class Local> const char* draw(Local local){
    timeval tv{};gettimeofday(&tv,nullptr);
    auto label=render(panel,last,tv.tv_sec,tv.tv_usec/1000,local);
    scan();
    if(lcd.rotate(flip))raster.invalidate();
    raster.draw(panel,lcd,[this](){scan();});
    int brightness=std::max(1,int(std::lround(level*lightScale*.1f)));
    lcd.brightness(pixel::alarm.ringing()?std::max(150,brightness):brightness);
    count++;
    return label;
  }
};
inline Unit device;
}
