#pragma once
#include "NoticeCards.hpp"
#ifdef ESP_PLATFORM
#include "driver/ledc.h"
#include "driver/gpio.h"
#endif

// Scheduling and touch input run locally. A Cast route appears only during a ring.
namespace pixel {
struct PocketAlarm {
  enum Phase : uint8_t { Idle, Ring, Snooze };
  static constexpr uint32_t duration=300000, delayMs=540000, holdMs=1500;
  Phase phase=Idle;
  uint32_t started=0,pressedAt=0;
  int shown=0;
  uint8_t speaker=0;
  bool single=false, disable=false, pressing=false, downBefore=false;
  bool firstClock=true;
  // A restored alarm due in the current minute must not play at startup.
  void prime(bool valid,bool enabled,uint32_t day,int minute,int schedule,uint32_t &last){
    if(!valid || !firstClock)return;
    firstClock=false;
    if(enabled && minute==schedule)last=day*1440u+uint32_t(minute)+1;
  }
  bool ringing() const {return phase==Ring;}

  const char* route() const {
    constexpr const char *names[]={"Speaker 1","Speaker 2","Speaker 3","Speaker 4"};
    return ringing() && speaker<4 ? names[speaker] : "Idle";
  }
  const char* status(bool enabled,bool valid) const {
    if(!enabled)return "Off";
    if(ringing())return "Ringing";
    if(phase==Snooze)return "Snoozed";
    return valid?"Armed":"Waiting for time";
  }
  void stop(){
    disable|=phase!=Idle && single;
    phase=Idle;
    pressing=false;
  }
  void snooze(uint32_t now){
    if(!ringing())return;
    phase=Snooze;
    pressing=false;
    started=now;
    shown=(shown+9)%1440;
  }
  bool touch(uint32_t now,bool down,bool twice){
    // A held finger must begin after the alarm. Do not count setup pressure
    // or a contact already in progress when the alarm first starts.
    bool edge=down&&!downBefore;
    downBefore=down;
    if(phase==Idle)return false;
    bool consume=ringing() || now-started<6000;
    if(edge){pressing=true;pressedAt=now;}
    if(!down)pressing=false;
    if(pressing && now-pressedAt>=holdMs){stop();return true;}
    if(twice && ringing())snooze(now);
    return consume;
  }
  static bool due(int repeat,int dow){
    return repeat==0 || repeat==1 || (repeat==2 && dow>=1 && dow<=5)
        || (repeat==3 && (dow==0 || dow==6));
  }
  // Same local-day and minute key as the 64x64 clock, including repeated
  // autumn hours. The key is persisted by the caller on this board only.
  bool tick(uint32_t now,bool enabled,bool valid,uint32_t day,int dow,
            int minute,int scheduled,int repeat,unsigned target,uint32_t& last){
    if(!enabled){phase=Idle;disable=pressing=false;return false;}
    if(ringing() && now-started>=duration)stop();
    if(disable){disable=false;return true;}
    if(phase==Snooze && now-started>=delayMs){phase=Ring;pressing=false;started=now;}
    if(ringing()&&valid)shown=minute;
    if(phase!=Idle || !valid || scheduled!=minute || !due(repeat,dow) || target>4)return false;
    uint32_t key=day*1440u+uint32_t(minute)+1;
    if(last==key)return false;
    last=key;
    speaker=uint8_t(target);
    single=repeat==0;
    phase=Ring;
    shown=minute;
    started=now;
    return false;
  }
  // GPIO26 drives the optional CYD speaker amplifier. Use a separate PWM
  // timer from the backlight. Peak duty is capped below 1.6 percent.
  uint32_t pulse(uint32_t now,bool local,int volume) const {
    if(!ringing() || speaker!=4 || !local || volume<=0 || now-started>=duration)return 0;
    uint32_t age=(now-started)%1600u;
    if(age<200 || age>=980)return 0;
    uint32_t u=(age-200)%420u;
    if(u>=300)return 0;
    uint32_t envelope=std::min<uint32_t>(80,std::min(u*2,300-u));
    return (uint32_t(std::min(volume,100))*64u*envelope+4000u)/8000u;
  }
#ifdef ESP_PLATFORM
  bool driving=false;
  uint32_t previous=0;
  void audio(uint32_t now,bool local,int volume){
    constexpr auto speed=LEDC_LOW_SPEED_MODE;
    constexpr auto channel=LEDC_CHANNEL_1;
    constexpr auto timer=LEDC_TIMER_1;
    uint32_t duty=pulse(now,local,volume);
    if(driving && (!ringing() || speaker!=4 || !local || volume<=0 || now-started>=duration)){
      ledc_stop(speed,channel,0);
      gpio_reset_pin(GPIO_NUM_26);
      driving=false;
      previous=0;
    }
    if(duty==previous)return;
    if(!driving){
      ledc_timer_config_t t{};
      t.speed_mode=speed;t.timer_num=timer;t.duty_resolution=LEDC_TIMER_12_BIT;
      t.freq_hz=800;t.clk_cfg=LEDC_AUTO_CLK;
      if(ledc_timer_config(&t)!=ESP_OK)return;
      ledc_channel_config_t c{};
      c.gpio_num=GPIO_NUM_26;c.speed_mode=speed;c.channel=channel;c.timer_sel=timer;
      if(ledc_channel_config(&c)!=ESP_OK)return;
      driving=true;
    }
    if(ledc_set_duty(speed,channel,duty)==ESP_OK && ledc_update_duty(speed,channel)==ESP_OK)
      previous=duty;
    else {
      ledc_stop(speed,channel,0);
      gpio_reset_pin(GPIO_NUM_26);
      driving=false;
      previous=0;
    }
  }
#endif
  const char* draw(Panel &p,uint32_t now) const {
    if(phase==Idle || (phase==Snooze && now-started>=6000))return nullptr;
    noticeCard(p,ringing()?9:10,now-started,shown/60,shown%60);
    using namespace wide_detail;
    text(p,ringing()?"2 TAPS SNOOZE":"IN 9 MIN",42,2,aqua);
    text(p,"HOLD STOP",124,2,gold);
    if(pressing) p.box(0,10,int(std::min(now-pressedAt,holdMs)*160/holdMs),2,gold);
    return ringing()?"Alarm":"Snoozed";
  }
};
inline PocketAlarm alarm;
} // namespace pixel
