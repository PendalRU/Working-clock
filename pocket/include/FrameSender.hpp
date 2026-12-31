#pragma once
#include "Lcd.hpp"
#include "esp_heap_caps.h"
#include "esp_timer.h"
#include "freertos/semphr.h"
#include <new>

namespace pixel {
// ESPHome and the touch controller stay on core 1. Only completed pictures
// cross to the low-priority LCD task. No scene or ESPHome object crosses with them.
class FrameSender {
  Panel first_;
  Panel *drawing_=&first_, *spare_=nullptr;
  Raster raster_;
  TaskHandle_t sender_=nullptr;
  SemaphoreHandle_t done_=nullptr;
  bool pending_=false, refresh_=true;
  struct Job {
    const Panel *picture=nullptr;
    bool flip=false, refresh=false, ok=false;
    uint32_t us=0, bytes=0, windows=0;
  } job_;

  template<class Poll> void transfer(Poll poll){
    const uint32_t start=uint32_t(esp_timer_get_time());
    lcd.sentBytes=lcd.windows=0;
    if(lcd.rotate(job_.flip)||job_.refresh)raster_.invalidate();
    job_.ok=raster_.stream(*job_.picture,lcd,poll);
    job_.us=uint32_t(esp_timer_get_time())-start;
    job_.bytes=lcd.sentBytes;
    job_.windows=lcd.windows;
  }
  static void run(void *arg){
    auto &self=*static_cast<FrameSender*>(arg);
    for(;;){
      ulTaskNotifyTake(pdTRUE,portMAX_DELAY);
      self.transfer([](){});
      xSemaphoreGive(self.done_);
    }
  }
  void record(){
    ++frames;
    us+=job_.us;
    bytes+=job_.bytes;
    windows+=job_.windows;
    if(job_.ok)++count;else ++failures;
  }
 public:
  Lcd lcd;
  uint32_t count=0,frames=0,us=0,bytes=0,windows=0,failures=0,dropped=0;
  bool parallel() const {return sender_!=nullptr;}
  bool begin(){
    if(!lcd.begin())return false;
#if !CONFIG_FREERTOS_UNICORE
    // Reserve room for Wi-Fi, encrypted API connections and future OTA.
    // Low-memory boards use the identical synchronous transfer path.
    constexpr auto caps=MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT;
    if(heap_caps_get_free_size(caps)<sizeof(Panel)+100*1024)return true;
    void *buf=heap_caps_malloc(sizeof(Panel),caps);
    if(!buf)return true;
    done_=xSemaphoreCreateBinary();
    if(done_&&xTaskCreatePinnedToCore(run,"lcd",4096,this,1,&sender_,0)==pdPASS){
      spare_=new(buf) Panel{};
    }else{
      if(done_)vSemaphoreDelete(done_);
      sender_=nullptr;
      done_=nullptr;
      heap_caps_free(buf);
    }
#endif
    return true;
  }
  Panel &drawing(){return *drawing_;}
  void invalidate(){refresh_=true;}
  // Only the main loop consumes statistics and reclaims the previous picture.
  void collect(){
    if(pending_&&xSemaphoreTake(done_,0)==pdTRUE){
      pending_=false;
      record();
    }
  }
  template<class Poll> void present(bool flip,Poll poll){
    collect();
    // A very slow transfer must never stall touch or queue stale animations.
    if(pending_){++dropped;return;}
    job_.picture=drawing_;
    job_.flip=flip;
    job_.refresh=refresh_;
    refresh_=false;
    if(!parallel()){
      transfer(poll);
      record();
      return;
    }
    // Every scene repaints the whole panel. Preserve non-pixel state as well.
    spare_->style=drawing_->style;
    spare_->opacity=drawing_->opacity;
    std::swap(drawing_,spare_);
    pending_=true;
    xTaskNotifyGive(sender_);
  }
};
} // namespace pixel
