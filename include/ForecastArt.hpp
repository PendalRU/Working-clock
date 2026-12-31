#pragma once
#include "Glance.hpp"
#include "Forecast.hpp"
#include "ForecastIcons.hpp"

namespace crew::forecast {
// Three-pixel digits keep 08:00 legible in a 21-pixel column.
inline void small(Canvas& c,int x,int y,int digit,Ink color){
  constexpr uint8_t rows[][5]={
    {7,5,5,5,7},{2,6,2,2,7},{7,1,7,4,7},{7,1,7,1,7},{5,5,7,1,1},
    {7,4,7,1,7},{7,4,7,5,7},{7,1,1,2,2},{7,5,7,5,7},{7,5,7,1,7}
  };
  for(int j=0;j<5;++j)for(int i=0;i<3;++i)
    if(rows[digit][j]&(4>>i))c.dot(x+i,y+j,color);
}

inline void windSpeed(Canvas& c,float speed){
  if(!(speed>=0 && speed<999))return;
  int k=int(lroundf(speed));
  int n=k>=100?3:k>=10?2:1;
  int x=n==3?0:n==2?1:3;
  constexpr Ink guide=0x65aabc, speedInk=0xc0eaff;
  constexpr int y=21;
  int width=n==3?4:6;
  c.box(x,y+1,width,1,guide);c.dot(x+width-1,y,guide);
  c.box(x+1,y+3,width,1,guide);c.dot(x+width,y+4,guide);
  x+=width+3;
  for(int i=n-1;i>=0;--i){small(c,x+i*4,y,k%10,speedInk);k/=10;}
  x+=4*n+1;
  // km/h
  constexpr uint16_t unit[]={0b1000'00000'0'01'0'100,0b1000'00000'0'01'0'100,
      0b1010'11111'0'01'0'111,0b1100'10101'0'10'0'101,0b1010'10101'0'10'0'101};
  for(int j=0;j<5;++j)for(int i=0;i<16;++i)
    if(unit[j]&(1<<(15-i)))c.dot(x+i,y+j,guide);
}

inline void draw(Canvas& c,uint32_t ms,std::string_view current,float temp,float wind,const Page& page){
  if(!page.any){glance::outside(c,ms,current,temp,wind);return;}
  for(auto& p:c.pixels)p=0;
  notice_art::Scene text{c,ms};
  currentIcon(c,3,0,current,page.night,ms);
  windSpeed(c,wind);
  text.word("NOW",38,1,0x5ce8c0);
  c.temperature(temp,29,10,2);

  // One weekday above each group of adjacent hours. At 14:00 the evening
  // is on the left and tomorrow's morning and afternoon share one heading.
  for(int i=0;i<3;){
    int end=i+1;
    while(end<3 && page.cols[end].day==page.cols[i].day)++end;
    const int left=i*21, right=end*21-1;
    const int x=(left+right)/2-8;
    const Ink color=i?0xa9aaff:0x72c9ff;
    for(int q=left+1;q<x-2;++q){
      c.dot(q,30,shade(color,86));c.dot(left+right-q,30,shade(color,86));
    }
    text.word(page.cols[i].weekday(),x,27,color);
    i=end;
  }
  for(int i=0;i<3;++i){
    const auto& col=page.cols[i];
    int x=i*21+2;
    constexpr Ink t=0xc9e7f7;
    small(c,x,35,col.hour/10,t); small(c,x+4,35,col.hour%10,t);
    c.dot(x+8,36,t);c.dot(x+8,38,t);
    small(c,x+10,35,0,t);small(c,x+14,35,0,t);
    if(i)c.box(x-2,42,1,19,0x132937);
    if(col.sample.condition)
      icon(c,x,41,col.sample.condition,col.night,ms);
    else c.box(x+6,48,5,1,0x65819a);
    c.temperature(col.sample.condition?col.sample.tenths*.1f:NAN,x,56);
  }
}
} // namespace crew::forecast
