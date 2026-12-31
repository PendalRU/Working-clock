#pragma once
#include "Crew64.hpp"
#include "Clouds.hpp"

namespace crew::city {
struct FlightLabel {
  static constexpr int duration=14000;
  static constexpr int altitude=27;
  static float center(int ms,bool left){
    const float x=-14.5f+92.f*progress(ms,0,duration);
    return left?63.f-x:x;
  }
  uint8_t columns[24*6]{};
  int len=0;
  // Five rows per glyph. Narrow letters leave room for longer city names.
  explicit FlightLabel(const char* city) {
    if(!city || !*city)return;
    static constexpr uint8_t rows[][5]={
      {6,9,15,9,9}, {14,9,14,9,14}, {7,8,8,8,7}, {14,9,9,9,14}, // ABCD
      {7,4,6,4,7}, {7,4,6,4,4}, {7,8,11,9,7}, {9,9,15,9,9},   // EFGH
      {7,2,2,2,7}, {7,1,1,9,6}, {9,10,12,10,9}, {4,4,4,4,7},  // IJKL
      {17,27,21,17,17}, {17,25,21,19,17}, {6,9,9,9,6}, {14,9,14,8,8}, // MNOP
      {14,17,17,19,15}, {14,9,14,10,9}, {7,8,6,1,14}, {7,2,2,2,2}, // QRST
      {9,9,9,9,6}, {17,17,10,10,4}, {17,17,21,27,17}, // UVW
      {17,10,4,10,17}, {17,10,4,4,4}, {15,1,6,8,15}, // XYZ
      {0,0,7,0,0}, {0,0,0,0,0}
    };
    for(int i=0;i<24 && city[i];++i){
      char ch=city[i];
      auto r=rows[ch>='A'&&ch<='Z'?ch-'A':ch=='-'?26:27];
      int bits=r[0]|r[1]|r[2]|r[3]|r[4];
      int width=bits>=16?5:bits>=8?4:bits?3:2;
      for(int b=width-1;b>=0;--b){
        for(int y=0;y<5;++y)if(r[y]&(1<<b))columns[len]|=1<<y;
        ++len;
      }
      ++len;
    }
    --len;
  }
  // The leftmost 17 columns always belong to outside temperature.
  static void departure(Canvas& c,const char* city,int ms,int top=1){
    if(!city || !*city || ms<=0 || ms>=duration)return;
    constexpr int start=17,room=64-start;
    int fade=std::min(ms,duration-ms);
    int bg=mix(256,0,ease(progress(fade,0,180)));
    for(int y=0;y<7;++y)for(int x=start;x<64;++x){
      Ink& ink=c.pixels[y*64+x];
      ink=shade(ink,bg);
    }
    if(bg)return;
    int light=mix(0,256,ease(progress(fade,180,430)));
    FlightLabel text(city);
    const int prefix=text.len+17<=room?17:0;
    int x=start+(text.len<=room?(room-text.len-prefix)/2:
          int(lroundf((room-text.len)*progress(ms,1500,duration-1500))));
    if(prefix){
      static constexpr uint8_t from[][5]={{7,4,6,4,4},{6,5,6,5,5},{7,5,5,5,7},{5,7,7,5,5}};
      for(int k=0;k<4;++k)for(int y=0;y<5;++y)for(int dx=0;dx<3;++dx)
        if(from[k][y]&(4>>dx))c.dot(x+4*k+dx,top+y,shade(0x66d4e8,light));
      x+=prefix;
    }
    for(int i=0;i<text.len;++i)if(x+i>=start && x+i<64)
      for(int y=0;y<5;++y)if(text.columns[i]&(1<<y))
        c.dot(x+i,top+y,shade(0xffffff,light));
  }
  static void arrival(sky::Layer& layer,const char* city,int ms,bool leftward){
    if(!city || !*city || ms<=0 || ms>=duration)return;
    FlightLabel text(city);
    float centerX=center(ms,leftward);
    float left=centerX-(text.len-1)*.5f;
    // Keep an oversized name readable in either direction of travel.
    if(text.len>64)left=(64-text.len)*progress(ms,1500,duration-1500);
    int light=mix(0,256,ease(progress(std::min(ms,duration-ms),0,520)));
    // Keep at least 80% of each stroke in its nearest column. A 50:50
    // split fills the one-pixel gaps and makes moving letters run together.
    int start=int(floorf(left));
    float shift=left-start;
    int frac=mix(0,256,.4f*ease(shift)+(shift>=.5f?.6f:0.f));
    for(int i=0;i<=text.len;++i){
      if(unsigned(start+i)>=64)continue;
      int a=i?text.columns[i-1]:0,b=i<text.len?text.columns[i]:0;
      for(int y=0;y<5;++y){
        layer.span(start+i,altitude-11+y,(a>>y)&1?0xffffff:0,
                   (b>>y)&1?0xffffff:0,frac,light);
      }
    }
  }
};
} // namespace crew::city
