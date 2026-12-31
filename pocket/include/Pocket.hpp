#pragma once
#include "Touch.hpp"
#include "FrameSender.hpp"
#include "Scene.hpp"
#include "esp_timer.h"
#include "esp_heap_caps.h"
#include <cstdio>
#include <string>
#include <sys/time.h>
namespace pixel {
struct Unit:Scene {
  FrameSender screen;
  Touch touch;
  uint32_t last=0,since=0;
  uint32_t deadline=0,renderTime=0,frames=0,late=0,lastScan=0,maxScan=0;
  int level=100;
  float lightScale=100;
  bool flip=false;
  bool displayOK=false,touchOK=false,active=false;
  static uint32_t ticks(){return uint32_t(esp_timer_get_time()/1000);}
  void begin(){
    displayOK=screen.begin();touchOK=touch.begin();
    since=ticks();
  }
  void tryScene(int code){cancel();cues.choose(code,ticks());}
  void tryPreview(){cancel();cues.choose(0,ticks());preview=true;previewAt=ticks();request=checking=false;}
  void scan(){
    auto before=touch.taps;
    uint32_t now=ticks();
    if(active)maxScan=std::max(maxScan,now-lastScan);
    lastScan=now;
    bool twice=touch.poll(now);
    if(pixel::alarm.touch(now,touch.down,twice))return;
    if(!active)return;
    if(cues.choice==21){
      if(touch.taps!=before)noticeTap(now-cues.choiceAt,twice);
    }else if(twice&&touch.gestures)request=true;
  }
  float fps(){
    auto now=ticks();
    screen.collect();
    float result=screen.count*1000.f/std::max<uint32_t>(1,now-since);
    since=now;screen.count=0;
    return result;
  }
  std::string timing(){
    screen.collect();
    char text[208];
    auto n=std::max(1u,unsigned(frames));
    auto done=std::max(1u,unsigned(screen.frames));
    snprintf(text,sizeof(text),
      "%s, %u frames, render %u us, TFT %u us, %u B, %u windows, >55ms %u, scan max %u ms, dropped %u, SPI errors %u, heap min %u",
      screen.parallel()?"dual":"single",unsigned(screen.frames),unsigned(renderTime/n),
      unsigned(screen.us/done),unsigned(screen.bytes/done),unsigned(screen.windows/done),
      unsigned(late),unsigned(maxScan),unsigned(screen.dropped),unsigned(screen.failures),
      unsigned(heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)));
    renderTime=frames=late=maxScan=0;
    screen.frames=screen.us=screen.dropped=screen.bytes=screen.windows=0;
    return text;
  }
  bool due(bool show){
    scan();
    if(!displayOK)return false;
    screen.collect();
    if((!show||!level)&&!pixel::alarm.ringing()){
      if(active){dismiss();cancel();cues.choose(0,ticks());party.reset();}
      if(active){screen.lcd.brightness(0);checking=preview=request=false;screen.invalidate();active=false;}
      return false;
    }
    // Keep a 50 ms cadence without accumulating ESPHome timer jitter.
    // A long stall, wake or touch starts a new period. Never replay a queue.
    const uint32_t now=ticks();
    if(active&&!request&&int32_t(now-deadline)<0)return false;
    if(active&&now-last>55)++late;
    if(!active||request||now-deadline>=50)deadline=now;
    deadline+=50;
    active=true;
    last=now;return true;
  }
  template<class Local> const char* draw(Local local){
    const uint32_t start=uint32_t(esp_timer_get_time());
    timeval tv{};gettimeofday(&tv,nullptr);
    auto label=render(screen.drawing(),last,tv.tv_sec,tv.tv_usec/1000,local);
    scan();
    renderTime+=uint32_t(esp_timer_get_time())-start;
    screen.present(flip,[this](){scan();});
    ++frames;
    int brightness=std::max(1,int(std::lround(level*lightScale*.1f)));
    screen.lcd.brightness(pixel::alarm.ringing()?std::max(150,brightness):brightness);
    return label;
  }
};
inline Unit device;
}
