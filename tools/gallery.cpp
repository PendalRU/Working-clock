#include "Beat.hpp"
#include "Clouds.hpp"
#include "Dance.hpp"
#include "Snowman.hpp"
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <ctime>

namespace {
using namespace crew;

constexpr int pitch=5, width=672, height=760, duration=16000;
unsigned char frame[height][width][3];
sky::CloudBank banks[2];

// Each panel shows a fixed local moment from the same winter, with natural
// clock changes and the actual date and lunar phase for that instant.
Clock localClock(int64_t epoch) {
  time_t seconds=epoch;
  tm z{};
  localtime_r(&seconds,&z);
  return {z.tm_hour,z.tm_min,z.tm_sec,z.tm_mday,z.tm_mon+1,z.tm_wday};
}

void slot(Canvas& c,int which,int ms) {
  // 27 December 19:29, 28 December 21:06, 31 December 23:53, 1 January 00:00.
  constexpr int64_t start[]={1798396192000LL,1798488365000LL,1798757599000LL,1798758000000LL};
  constexpr int offset[]={2080,1600,2500,6630};
  uint32_t t=ms+offset[which];
  int64_t stamp=start[which]+t;
  View v;
  realTime(v,stamp/1000,int(stamp%1000),true,localClock);
  v.moon=moonPhase(stamp/1000);
  v.townMs=t+5400;
  v.lively=true;
  v.rainGear=which==0;
  c.draw(v);
  if(which<2){
    bool snow=which==1;
    auto weather=snow?Weather::Snow:Weather::Downpour;
    if(snow)drawSnowman(c,v,t);
    else if(!ms){
      Plan plan(v);
      assert(plan.count>=3 && plan.crew[0].leftIn && plan.crew[0].leftOut);
    }
    drawWeather(c,weather,t);
    auto& bank=banks[which];
    bank.advance(t,snow?11.f:28.f,snow?105.f:282.f,snow?59.f:78.f,true);
    bank.draw(c,weather);
  }else if(which==2){
    static DanceStage show;
    show.draw(c,v,t,true);
  }else{
    assert(v.live.hour==0 && v.live.minute==0 && v.live.month==1 && v.live.day==1);
    drawFireworks(c,t);
  }
}

void ink(int x,int y,Ink color){
  for(int k=0;k<3;++k)frame[y][x][k]=(color>>(16-8*k))&255;
}

void backdrop(){
  for(int y=0;y<height;++y)for(int x=0;x<width;++x)
    ink(x,y,0x0d1521);
  // Tiny pixel illustrations on the shared header, clear of the LED art.
  static constexpr const char* icons[4][11]={
    {".....x.....","...xxxxx...","..xxxxxxx..",".xxxxxxxxx.","xxxxxxxxxxx",
     "x..x.x.x..x",".....x.....",".....x.....",".....x.....","...x.x.....","....x......"},
    {".....x.....","..x..x..x..","...x.x.x...","x...xxx...x",".x...x...x.","xxxxxxxxxxx",
     ".x...x...x.","x...xxx...x","...x.x.x...","..x..x..x..",".....x....."},
    {"...........","......xxxx.","..xxxxxx.x.","..x......x.","..x......x.","..x......x.",
     "..x....xxx.","..x...xxxx.","xxx....xx..","xxx........",".x........."},
    {".....x.....",".x.......x.","..x..x..x..","...x...x...",".....x.....","x.x.xxx.x.x",
     ".....x.....","...x...x...","..x..x..x..",".x.......x.",".....x....."}
  };
  constexpr Ink colors[]={0x6abfff,0xadeddc,0xec99da,0xffbc56};
  constexpr int left[]={123,454,113,427};
  for(int n=0;n<4;++n) {
    for(int y=0;y<11;++y)for(int x=0;x<11;++x)if(icons[n][y][x]=='x')
      for(int dy=0;dy<2;++dy)for(int dx=0;dx<2;++dx)
        ink(left[n]+2*x+dx,380*(n/2)+14+y*2+dy,colors[n]);
    const int l=8+(n%2)*336,top=48+(n/2)*380;
    for(int y=-2;y<321;++y)for(int x=-2;x<321;++x)
      ink(l+x,top+y,0x223447);
  }
}

void matrix(const Canvas& c,int n){
  int x0=8+(n%2)*336,y0=48+(n/2)*380;
  for(int y=0;y<64;++y)for(int x=0;x<64;++x) {
    auto color=c.pixels[64*y+x];
    Ink lit=0;
    for(int k=0;k<3;++k)
      lit=(lit<<8)|std::max(7+3*k,int((color>>(16-8*k))&255u));
    for(int j=0;j<pitch;++j)for(int i=0;i<pitch;++i){
      // A dark gap between lit diodes reproduces the physical pixel grid.
      bool seam=j==pitch-1 || i==pitch-1;
      ink(x0+x*pitch+i,y0+y*pitch+j,seam?shade(lit,43)+0x020406:lit);
    }
  }
}
}

int main() {
  setenv("TZ","CET-1",1);
  tzset();
  backdrop();
  crew::Canvas canvas;
  for(int ms=0;ms<duration;ms+=50){
    for(int i=0;i<4;++i){
      slot(canvas,i,ms);
      matrix(canvas,i);
    }
    if(std::fwrite(frame,sizeof frame,1,stdout)!=1)return 1;
  }
}
