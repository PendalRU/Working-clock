#pragma once
#include "Alarm.hpp"
#include "driver/i2s_std.h"
#include "driver/gpio.h"
#include <string.h>

namespace crew {
// Only a local alarm allocates I2S. The amplifier stays off during startup.
struct BoardSound {
  enum Mode { Quiet, Play };
  Mode mode=Quiet;
  i2s_chan_handle_t channel=nullptr;
  uint32_t samples=0, changed=0;
  bool fault=false, amp=false;
  static constexpr int frames=160;
  int16_t block[frames*2]{};

  void setup() {
    gpio_set_level(GPIO_NUM_11,0);
    gpio_set_direction(GPIO_NUM_11,GPIO_MODE_OUTPUT);
  }
  void close() {
    gpio_set_level(GPIO_NUM_11,0);
    amp=false;
    if(channel) {
      if(mode==Play)i2s_channel_disable(channel);
      i2s_del_channel(channel);
      channel=nullptr;
    }
    memset(block,0,sizeof(block));
    samples=0;
    mode=Quiet;
  }
  bool open(uint32_t now) {
    i2s_chan_config_t chan=I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0,I2S_ROLE_MASTER);
    chan.dma_desc_num=6;
    chan.dma_frame_num=frames;
    chan.auto_clear=true;
    if(i2s_new_channel(&chan,&channel,nullptr)!=ESP_OK)return false;
    i2s_std_config_t cfg{};
    cfg.clk_cfg=I2S_STD_CLK_DEFAULT_CONFIG(16000);
    cfg.slot_cfg=I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT,I2S_SLOT_MODE_STEREO);
    cfg.gpio_cfg.mclk=GPIO_NUM_12;
    cfg.gpio_cfg.bclk=GPIO_NUM_43;
    cfg.gpio_cfg.ws=GPIO_NUM_38;
    cfg.gpio_cfg.dout=GPIO_NUM_21;
    cfg.gpio_cfg.din=I2S_GPIO_UNUSED;
    if(i2s_channel_init_std_mode(channel,&cfg)!=ESP_OK || i2s_channel_enable(channel)!=ESP_OK)
      return false;
    mode=Play;
    changed=now;
    return true;
  }
  void service(uint32_t now,Mode next,float volume) {
    if(next!=Play) {
      if(mode!=Quiet)close();
      fault=false;
      return;
    }
    if(mode!=Play) {
      if(!open(now)) {
        close();fault=true;return;
      }
      fault=false;
    }
    const bool audible=volume>0.f && volume<=100.f;
    if(audible!=amp && (!audible || now-changed>110)) {
      amp=audible;
      gpio_set_level(GPIO_NUM_11,amp);
    }
    // At most 60 ms of samples per pass. Never block the display or HA.
    for(int batch=0;batch<6;++batch) {
      size_t n=0;
      const float gain=audible ? volume*.01f*fminf(1.f,.24f+samples/480000.f):0.f;
      for(int i=0;i<frames;i++)block[2*i]=block[2*i+1]=alertSample(samples+i,gain);
      esp_err_t result=i2s_channel_write(channel,block,sizeof(block),&n,0);
      samples+=n/4;
      if(result!=ESP_OK && result!=ESP_ERR_TIMEOUT){
        close();fault=true;return;
      }
      if(n<sizeof(block))break;
    }
  }
};
inline BoardSound sound;
} // namespace crew
