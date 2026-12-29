#pragma once
#include <cassert>
constexpr int GPIO_NUM_11=11,GPIO_NUM_12=12,GPIO_NUM_21=21,GPIO_NUM_38=38,GPIO_NUM_43=43;
constexpr int GPIO_MODE_OUTPUT=1;
namespace sim {
inline bool amplifier=false;
inline unsigned starts=0;
}
inline int gpio_set_direction(int pin,int mode){
  assert(pin==GPIO_NUM_11 && mode==GPIO_MODE_OUTPUT);
  return 0;
}
inline int gpio_set_level(int pin,int level){
  assert(pin==GPIO_NUM_11);
  if(level)++sim::starts;
  sim::amplifier=level!=0;
  return 0;
}
