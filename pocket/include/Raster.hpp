#pragma once
#include <cstdint>
#include <cstring>
#include "Panel.hpp"

namespace pixel {

// Updates are 2 x 4 logical pixels. Each signature covers four pairs.
// Keep the clock's original 2 x 2 subpixel shading even on a partial update.
class Raster {
  static constexpr int cols=160, rows=120, tw=2, th=4, nx=cols/tw, ny=rows/th;
  static constexpr int maxSpan=80, joinGap=6;
  uint32_t previous_[ny][nx]{};
  int sweep_=0;
  bool fresh_=true;

  static inline uint32_t checksum(const uint16_t *src) {
    // Word loads are aligned on the panel, memcpy also honours strict aliasing.
    uint32_t h=0x9e3779b9u;
    for(int j=0;j<th;j++){
      uint32_t pair;
      std::memcpy(&pair,src+j*cols,sizeof(pair));
      h=(h^pair)*0x85ebca6bu;
      h=(h<<13)|(h>>19);
    }
    return h;
  }

  template<bool wire> static inline uint16_t order(uint16_t c) {
    if constexpr(wire)return __builtin_bswap16(c);
    return c;
  }

  template<bool wire> static void expand(const uint16_t *src,int count,uint16_t *dest){
    auto *lower=dest+count*2;
    for(int i=0;i<count;i++){
      const uint16_t face=src[i]?src[i]:0x0021;
      const uint16_t edge=face-((face>>3)&0x18e3);
      dest[i*2]=order<wire>(face);
      dest[i*2+1]=lower[i*2]=order<wire>(edge);
      lower[i*2+1]=order<wire>((edge>>1)&0x7bef);
    }
  }

 public:
  static constexpr int stripPixels=maxSpan*th*4;
  void invalidate(){fresh_=true;}

  // The target lends us the idle DMA buffer. Only submit() can hand it to SPI.
  // Never reuse an in-flight buffer or change D/C while a transfer is active.
  template<bool wire=true,class Target,class Poll>
  __attribute__((optimize("O3"))) bool stream(const Panel &p,Target &lcd,Poll poll){
    static_assert(sizeof(p.pixels)==cols*rows*2,"Expected a 160 x 120 RGB565 frame");
    bool ok=true;
    for(int ty=0;ty<ny&&ok;ty++){
      const int y=ty*th;
      const auto *base=p.pixels+y*cols;
      const bool repair=fresh_||ty==sweep_;
      int start=-1,end=0;
      auto emit=[&](){
        const int w=end-start;
        auto *dst=lcd.nextStrip();
        for(int j=0;j<th;j++)
          expand<wire>(base+j*cols+start,w,dst+j*w*4);
        ok=lcd.submit(start*2,y*2,w*2,th*2);
        poll();
      };
      for(int tx=0;tx<nx;tx++){
        const int x=tx*tw;
        auto &old=previous_[ty][tx];
        const auto h=checksum(base+x);
        if(!repair&&old==h)continue;
        old=h;
        // A short unchanged gap is cheaper than opening another TFT window.
        if(start>=0&&(x-end>joinGap||x+tw-start>maxSpan)){
          emit();
          if(!ok)break;
          start=-1;
        }
        if(start<0)start=x;
        end=x+tw;
      }
      if(start>=0&&ok)emit();
      else poll();
    }
    ok=lcd.finish()&&ok;
    // Repair a lost update immediately, and sweep the display every 30 frames.
    fresh_=!ok;
    if(ok)sweep_=(sweep_+1)%ny;
    return ok;
  }

  // Native-endian sink for offline rendering and the frame comparison tests.
  template<class LCD,class Poll> void draw(const Panel &p,LCD &lcd,Poll poll){
    struct Sink {
      LCD &display;
      uint16_t data[stripPixels];
      uint16_t *nextStrip(){return data;}
      bool submit(int x,int y,int w,int h){display.stripWindow(x,y,w,h,data);return true;}
      bool finish(){return true;}
    } sink{lcd,{}};
    stream<false>(p,sink,poll);
  }
};
} // namespace pixel
