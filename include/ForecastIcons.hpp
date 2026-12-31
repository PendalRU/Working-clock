#pragma once
#include "Crew64.hpp"
#include <string_view>

namespace crew::forecast {
namespace detail {
// A 17 by 14 drawing grid shared by the forecast and the larger current icon.
// Map edges rather than centres so adjacent pixels always touch.
template<int W,int H> struct SkyIcon {
  Canvas& c;
  int left,top;
  uint32_t ms;
  void p(int x,int y,Ink ink)const{
    if(unsigned(x)>=17 || unsigned(y)>=14)return;
    int u=(x*W+8)/17,v=(y*H+7)/14;
    c.box(left+u,top+v,((x+1)*W+8)/17-u,((y+1)*H+7)/14-v,ink);
  }
  int pulse(int offset=0)const{
    return 193+int(62*sinf((int(ms%3000)+offset)*.0020943951f));
  }
  void clear(bool moon,bool behind)const{
    int x=behind?5:moon?7:8,y=behind?5:6;
    int r=behind?3:moon?5:4;
    if(moon){
      for(int i:{0,1}){
        int a=x+(i?6:3),b=y+(i?(behind?-1:1):-4);
        Ink glint=shade(0xffde81,pulse(1250*i));
        p(a,b,glint);
        for(int d:{-1,1}){
          p(a+d,b,shade(glint,150));p(a,b+d,shade(glint,150));
        }
      }
    }else{
      for(int i:{-1,1})for(int k:{0,1}){
        Ink ray=shade(0xff9918,pulse(550*i));
        p(x+i*(r+2+k),y,ray);p(x,y+i*(r+2+k),ray);
        for(int j:{-1,1})p(x+i*(r+k),y+j*(r+k),shade(0xffc81b,pulse(880*j)));
      }
    }
    for(int j=-r;j<=r;++j)for(int i=-r;i<=r;++i){
      int d=i*i+j*j;
      if(d>r*r+r/2)continue;
      if(moon){
        int a=i-r/2-1,b=j+r/2;
        if(a*a+b*b>r*r)p(x+i,y+j,j>=r-1?0x79b9f4:0xd9f4ff);
      }else p(x+i,y+j,d>=r*r-r || j>=r-1?0xff9112:j<0?0xffea58:0xffc421);
    }
  }
  void cloud(int x,int y,bool dark=false)const{
    static constexpr char shape[][16]={
      "      ***      ",
      "     *oooo     ",
      "  ***oooooo    ",
      " *ooooooooo.** ",
      "*ooooooo...ooo.",
      ".oo..........._",
      " _____________ "
    };
    for(int j=0;j<7;++j)for(int i=0;i<15;++i){
      char a=shape[j][i];
      if(a==' ')continue;
      Ink color=a=='*'?shade(0xf8fdff,225+(pulse(-160*i)-193)/2):
          a=='o'?0xc2e0fa:a=='.'?0x8db7e4:0x527fb6;
      if(dark)color=a=='*'?0xadbff1:a=='o'?0x8d99d8:a=='.'?0x6778ba:0x465888;
      p(x+i,y+j,color);
    }
  }
  void wind(bool withCloud)const{
    // Two gusts curl in opposite directions, with a bright moving crest.
    for(int side:{-1,1}){
      int end=side<0?12:8,y=withCloud?10:6+(side<0?0:3);
      if(withCloud && side>0){
        for(int x=3;x<10;++x)p(x,12,shade(0x94dafe,pulse(-190*x)));
        break;
      }
      for(int x=side<0?1:3;x<=end;++x)
        p(x,y,shade(0x65f4e3,pulse(-190*x)));
      p(end+1,y+side,0x92e9fe);p(end+2,y+2*side,0x92e9fe);
      p(end-2,y+2*side,0x92e9fe);
      for(int x=-1;x<=1;++x)p(end+x,y+3*side,0xbeffff);
    }
  }
  void draw(std::string_view weather,bool night)const{
    if(weather=="sunny" || weather=="clear-night"){
      clear(weather=="clear-night" || night,false);return;
    }
    if(weather=="partlycloudy"){clear(night,true);cloud(2,6);return;}
    if(weather=="cloudy"){cloud(0,2,true);cloud(2,5);return;}
    if(weather=="windy" || weather=="windy-variant"){
      if(weather=="windy-variant")cloud(1,0);
      wind(weather=="windy-variant");return;
    }
    if(weather=="fog"){
      cloud(1,0);
      for(int j=0;j<3;++j)for(int i=0;i<12;++i)
        p(1+i+(j==1?2:0),8+2*j,shade(0x91cece,pulse(1000*j-140*i)));
      return;
    }
    if(weather=="exceptional"){
      Ink edge=shade(0xff7022,pulse());
      for(int j=0;j<13;++j)for(int i=-j/2-1;i<=j/2+1;++i)
        p(8+i,j,abs(i)>j/2||j>=12?edge:0x791b13);
      for(int j=3;j<=10;++j)if(j!=8)p(8,j,0xfffcab);
      return;
    }
    bool storm=weather=="lightning"||weather=="lightning-rainy";
    bool rain=weather=="rainy"||weather=="pouring"||weather=="lightning-rainy";
    bool sleet=weather=="snowy-rainy",snow=weather=="snowy",hail=weather=="hail";
    if(!(storm||rain||sleet||snow||hail)){
      for(int i=5;i<=11;++i)p(i,6,0x85a4ba);
      return;
    }
    bool heavy=weather=="pouring";
    cloud(1,0,heavy||storm);
    if(storm){
      static constexpr int bolt[]={6,12,24,63,6,12,16};
      for(int j=0;j<7;++j)for(int i=0;i<6;++i)if(bolt[j]&(32>>i))
        p(5+i,7+j,ms%1650<220?0xfff773:0xffb429);
    }
    if(!rain&&!snow&&!sleet&&!hail)return;
    int count=heavy?5:3;
    for(int i=0;i<count;++i){
      if(storm&&i==1)continue;
      int x=8+(i-count/2)*(heavy?3:5);
      if(snow || (sleet&&i==1) || hail){
        int y=9+int((ms/(hail?130:240)+i*2)%4);
        if(hail){
          for(int k=0;k<4;++k)p(x+k%2,y+k/2,k<2?0xd9ffff:0x8a99fc);
        }else{
          p(x,y,0xffffff);
          for(int d:{-1,1}){p(x+d,y,0x91e5ff);p(x,y+d,0xbdefff);}
        }
      }else{
        for(int j=0;j<5;++j){
          int phase=(int(ms/(heavy?75:105))+i*3+7-j)%5;
          if(phase<(heavy?4:3))p(x-j/2+1,j+8,phase?0x2d9dff:0x54ddff);
        }
      }
    }
  }
};
} // namespace detail

inline void icon(Canvas& c,int x,int y,std::string_view condition,bool night,uint32_t ms){
  detail::SkyIcon<17,14>{c,x,y,ms}.draw(condition,night);
}
inline void currentIcon(Canvas& c,int x,int y,std::string_view condition,bool night,uint32_t ms){
  detail::SkyIcon<24,20>{c,x,y,ms}.draw(condition,night);
}
} // namespace crew::forecast
