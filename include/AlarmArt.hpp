#pragma once
#include "Crew64.hpp"
#include "Alarm.hpp"
namespace crew {
inline void alarmIcon(Canvas& c,uint32_t elapsed,bool animated,bool snooze){
  // A swinging brass bell under the digits. Keep the date and time visible.
  float a=animated&&!snooze?sinf(float(elapsed%760)*.00826735f):0.f;
  int x=31+int(lroundf(2*a)), y=floorY-12;
  c.box(x-1,y,3,2,0xffd982);
  for(int j=0;j<7;j++){
    int half=j==0?2:j<3?3:j<6?4:5;
    c.box(x-half,y+2+j,half*2+1,1,snooze?0x679bc1:0xfea421);
    c.dot(x-half+1,y+2+j,snooze?0xa9d7ec:0xffed85);
  }
  c.box(x-5,y+9,11,1,snooze?0x97e2fa:0xffcc48);
  c.box(x-1-int(2*a),y+10,3,2,0xffce68);
  for(int side:{-1,1}) {
    int u=x+side*7;
    if(!snooze) {
      c.box(u,y+2,1,5,0xffbe4d);
      if(fabsf(a)>.42f){c.box(u+3*side,y+1,1,7,0xf9883a);c.dot(u+2*side,y,0xffd373);}
    } else {
      c.box(u-1,y,3,1,0xaceaff);c.dot(u,y+1,0xaceaff);c.box(u-1,y+2,3,1,0xaceaff);
    }
  }
}
} // namespace crew
