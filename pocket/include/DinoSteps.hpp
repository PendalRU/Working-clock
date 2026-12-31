// Shared by the two clock renderers. Ages are relative to the visitor, so
// drawing a missed frame never replays an impact or changes the stride.
#ifndef CREW_DINO_STEPS_HPP
#define CREW_DINO_STEPS_HPP
#include <cmath>
#include <cstring>

namespace crew {
struct DinoSteps {
  static constexpr int first=1650, period=640, count=8;
  static constexpr int last=first+(count-1)*period;
  int index,elapsed;
  float travel,lift;
  explicit DinoSteps(int age){
    const int t=age-first+period;
    const int phase=t<0?0:t>count*period?count*period:t;
    index=phase/period-1;
    elapsed=age-first-index*period;
    const float u=float(phase%period)/period;
    const float f=u*u*(3.f-2.f*u);
    travel=index+1+f;
    lift=4.f*f*(1.f-f);
  }
  bool contact() const {return index>=0 && elapsed>=0 && elapsed<140;}
  // Relative foot offset. The planted foot stays at the same world
  // position as the body moves forward. Only the free foot lifts.
  bool swing(int leg)const{return leg!=((index+1)&1);}
  int foot(int leg,int span)const{
    const int move=int(lroundf(span*travel))-(index+1)*span;
    return (swing(leg)?1:-1)*(move-span/2);
  }
  template<int width,int height,class Pixel>
  void shake(Pixel (&pixels)[width*height]) const {
    // One logical pixel down on contact, a short sideways recoil, rest.
    // Redrawn from the original scene on each tick. No extra framebuffer.
    if(!contact())return;
    if(elapsed<76){
      std::memmove(pixels+width,pixels,(height-1)*width*sizeof(Pixel));
      std::memset(pixels,0,width*sizeof(Pixel));
    }else{
      const int to=index&1,from=1-to;
      for(int y=0;y<height;++y){
        Pixel* row=pixels+y*width;
        std::memmove(row+to,row+from,(width-1)*sizeof(Pixel));
        // Extend just the edge of the city instead of wrapping a column.
        row[to?0:width-1]=row[to?1:width-2];
      }
    }
  }
};
}
#endif
