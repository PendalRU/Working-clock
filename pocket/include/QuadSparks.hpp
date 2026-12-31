#pragma once
#include "Dial.hpp"

namespace quad {

// Both high-resolution dials keep the two pairs of warm sparks from the
// 64px clock. Clear their thicker bevels and leave a short fading tail.
inline void installationSparks(pixel::Panel &p,const pixel::dial::Work &work,int since) {
  constexpr int dx[]={0,9,9,0,-9,-9,0}, cy[]={22,34,58,70,58,34,46};
  if(!work.count||since < -15000)return;
  for(int n=0;n<work.count;++n){
    const auto &part=work.parts[n];
    const auto &tape=*part.tape;
    // Each tape frame begins with the installed masks, one per affected
    // digit or all four for a relay. Read rising edges directly so skipped
    // frames, midnight and the hand-off from one worker to another are safe.
    int frame=part.frame;
    if(frame<=0||frame>=480)continue;
    const int first=part.full?(&tape==pixel::models::clips+22?1:0):part.digit;
    const int end=part.full?4:part.digit+1;
    for(int age=(since+15000)%50;age<230&&frame>0;age+=50,--frame){
      const auto *before=tape.frames+tape.offset[frame-1];
      const auto *after=tape.frames+tape.offset[frame];
      for(int digit=first;digit<end;++digit){
        if(!(digit<2?p.style.hours:p.style.minutes))continue;
        const int offset=part.full?digit:0;
        int fitted=after[offset]&~before[offset]&work.masks[digit];
        if(!fitted)continue;
        const int drift=age/80;
        for(int j=0;j<7;++j)if(fitted&(1<<j)){
          const int x=pixel::dial::center[digit]+dx[j],y=cy[j];
          for(int sign:{-1,1}){
            const int a=4+2*drift,b=7+2*drift;
            if(drift){
              p.tint(x+sign*(a-1),y-a+1,0xfff49e,.45f);
              p.tint(x+sign*(b-1),y+a-2,0xff9337,.45f);
            }
            p.dot(x+sign*a,y-a,0xfff49e);
            p.dot(x+sign*b,y+a-1,0xff9337);
          }
        }
      }
    }
  }
}
} // namespace quad
