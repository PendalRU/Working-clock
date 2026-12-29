#pragma once
#include "gpio.h"
#include <cstddef>
#include <cstdint>
#include <cstring>
using esp_err_t=int;
constexpr int ESP_OK=0,ESP_ERR_TIMEOUT=1,ESP_FAIL=-1;
constexpr int I2S_NUM_0=0,I2S_ROLE_MASTER=1,I2S_GPIO_UNUSED=-1;
constexpr int I2S_DATA_BIT_WIDTH_16BIT=16,I2S_SLOT_MODE_STEREO=2;
struct i2s_chan_config_t {
  int id,role,dma_desc_num=0,dma_frame_num=0;
  bool auto_clear=false;
};
struct i2s_std_config_t {
  struct Clock {int sample_rate_hz;} clk_cfg;
  struct Slot {int data_bit_width,slot_mode;} slot_cfg;
  struct Pins {int mclk,bclk,ws,dout,din;} gpio_cfg;
};
#define I2S_CHANNEL_DEFAULT_CONFIG(id,role) i2s_chan_config_t{id,role}
#define I2S_STD_CLK_DEFAULT_CONFIG(rate) i2s_std_config_t::Clock{rate}
#define I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(bits,slots) i2s_std_config_t::Slot{bits,slots}

namespace sim {
struct Channel {
  bool allocated=false,configured=false,running=false;
  unsigned opened=0,closed=0;
};
inline Channel tx;
enum Failure { None, Allocate, Configure, Enable, Write };
inline Failure failure=None;
inline unsigned rxRequests=0,writes=0,available=0;
inline int16_t output[320]{};
}
using i2s_chan_handle_t=sim::Channel*;
inline int i2s_new_channel(const i2s_chan_config_t* cfg,i2s_chan_handle_t* tx,i2s_chan_handle_t* rx){
  if(rx)++sim::rxRequests;
  assert(!rx && tx && !sim::tx.allocated);
  assert(cfg->id==I2S_NUM_0 && cfg->auto_clear && cfg->role==I2S_ROLE_MASTER);
  assert(cfg->dma_frame_num==160 && cfg->dma_desc_num==6);
  if(sim::failure==sim::Allocate)return ESP_FAIL;
  sim::tx.allocated=true;
  ++sim::tx.opened;
  *tx=&sim::tx;
  return ESP_OK;
}
inline int i2s_channel_init_std_mode(i2s_chan_handle_t ch,const i2s_std_config_t* cfg){
  assert(ch==&sim::tx && ch->allocated && !ch->configured);
  assert(cfg->clk_cfg.sample_rate_hz==16000);
  assert(cfg->slot_cfg.data_bit_width==16 && cfg->slot_cfg.slot_mode==2);
  assert(cfg->gpio_cfg.mclk==12 && cfg->gpio_cfg.bclk==43 && cfg->gpio_cfg.ws==38);
  assert(cfg->gpio_cfg.dout==21 && cfg->gpio_cfg.din==I2S_GPIO_UNUSED);
  if(sim::failure==sim::Configure)return ESP_FAIL;
  ch->configured=true;
  return ESP_OK;
}
inline int i2s_channel_enable(i2s_chan_handle_t ch){
  assert(ch==&sim::tx && ch->allocated && ch->configured && !ch->running);
  if(sim::failure==sim::Enable)return ESP_FAIL;
  ch->running=true;
  return ESP_OK;
}
inline int i2s_channel_disable(i2s_chan_handle_t ch){
  assert(ch==&sim::tx && ch->running && !sim::amplifier);
  ch->running=false;
  return ESP_OK;
}
inline int i2s_del_channel(i2s_chan_handle_t ch){
  assert(ch==&sim::tx && ch->allocated && !ch->running);
  ch->allocated=ch->configured=false;
  ++ch->closed;
  return ESP_OK;
}
inline int i2s_channel_write(i2s_chan_handle_t ch,const void* data,size_t n,size_t* sent,unsigned wait){
  assert(ch==&sim::tx && ch->running && wait==0 && n==sizeof(sim::output));
  *sent=0;
  if(sim::failure==sim::Write)return ESP_FAIL;
  if(!sim::available)return ESP_ERR_TIMEOUT;
  --sim::available;
  ++sim::writes;
  std::memcpy(sim::output,data,n);
  *sent=n;
  return ESP_OK;
}
