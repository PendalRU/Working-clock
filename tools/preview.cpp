#include "Crew64.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>
// The USB firmware and this renderer use the same clock, geometry and pixel buffer.
// Magnify to emulate the gaps between physical diodes, without external assets.
using namespace crew;
int main(int argc,char** argv){
  int from=argc>1?atoi(argv[1]):0;
  int to=argc>2?atoi(argv[2]):demoLength;
  bool raw=argc>3 && !strcmp(argv[3],"raw");
  bool ordinary=argc>4 && !strcmp(argv[4],"ordinary");
  const bool reverse=argc>4 && !strcmp(argv[4],"reverse");
  const int minute=ordinary?26:argc>4 && !reverse?atoi(argv[4]):-1;
  const float phase=moonPhase(1798401540);
  const int scale=raw?1:10;
  Canvas canvas;
  for(int t=from;t<to;t+=50) {
    const Clock date{20,59,0,27,12,0};
    View v;demo(v,t,&date);
    v.moon=phase;
    if(reverse) {
      v.before={21,0,0,27,12,0};v.after={20,59,59,27,12,0};
      v.live=t<1600+turn?v.before:v.after;
      if(v.phase<0)v.before=v.after=v.live;
      v.showSeconds=false;
    }
    if(minute>=0 && minute<59){
      v.before={14,minute,59,27,12,0};v.after={14,minute+1,0,27,12,0};
      v.live=t<1600+turn?v.before:v.after;v.live.second=(arrive+t-1600)/1000%60;
      if(v.phase<0) v.before=v.after=v.live;
    }
    canvas.draw(v);
    for(int y=0;y<64;y++) for(int sy=0;sy<scale;++sy) {
      unsigned char row[64*10*3];
      int idx=0;
      for(int x=0;x<64;x++) {
        const auto color=canvas.pixels[64*y+x];
        for(int sx=0;sx<scale;++sx) {
          int u=abs(2*sx-9),b=abs(2*sy-9);
          int w=raw?256:(u==9||b==9?45:(u==7&&b==7)?150:256);
          for(int shift=16;shift>=0;shift-=8){
            int c=((color>>shift)&255)*w/256;
            int floor=raw?0:(u==9||b==9?4:9)+(16-shift)/4;
            row[idx++]=c>floor?c:floor;
          }
        }
      }
      if(fwrite(row,1,idx,stdout)!=size_t(idx)) return 1;
    }
  }
}
