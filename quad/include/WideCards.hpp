#pragma once
#include "Panel.hpp"
#include "Forecast.hpp"

// The 128 px Check scenes adapted to a 160 by 120 CYD canvas.
namespace pixel {
namespace wide_detail {
constexpr uint32_t ice=0xc6f4ff, gold=0xffbf4a, mint=0x60fbc0, aqua=0x64d6ff,
                   cream=0xfffade, coral=0xff7844, slate=0x6697b2, dim=0x254563;
constexpr float tau=6.28318530718f;
inline int ir(float n){return int(lroundf(n));}

// Proportional lettering from quad128/cards128.py. * is degree and ~ is subscript 2.
struct Glyph {char ch; uint8_t width,rows[7];};
inline constexpr Glyph alphabet[]={
  {'A',5,{14,17,17,31,17,17,17}},
  {'B',5,{30,17,17,30,17,17,30}},
  {'C',5,{15,16,16,16,16,16,15}},
  {'D',5,{30,17,17,17,17,17,30}},
  {'E',5,{31,16,16,30,16,16,31}},
  {'F',5,{31,16,16,30,16,16,16}},
  {'G',5,{14,17,16,23,17,17,14}},
  {'H',5,{17,17,17,31,17,17,17}},
  {'I',3,{7,2,2,2,2,2,7}},
  {'J',5,{7,2,2,2,2,18,12}},
  {'K',5,{17,18,20,24,20,18,17}},
  {'L',5,{16,16,16,16,16,16,31}},
  {'M',5,{17,27,21,21,17,17,17}},
  {'N',5,{17,25,25,21,19,19,17}},
  {'O',5,{14,17,17,17,17,17,14}},
  {'P',5,{30,17,17,30,16,16,16}},
  {'Q',5,{14,17,17,17,21,18,13}},
  {'R',5,{30,17,17,30,20,18,17}},
  {'S',5,{15,16,16,14,1,1,30}},
  {'T',5,{31,4,4,4,4,4,4}},
  {'U',5,{17,17,17,17,17,17,14}},
  {'V',5,{17,17,17,17,17,10,4}},
  {'W',5,{17,17,17,21,21,21,10}},
  {'X',5,{17,17,10,4,10,17,17}},
  {'Y',5,{17,17,10,4,4,4,4}},
  {'Z',5,{31,1,2,4,8,16,31}},
  {'0',5,{14,17,17,17,17,17,14}},
  {'1',5,{4,12,4,4,4,4,14}},
  {'2',5,{14,17,1,2,4,8,31}},
  {'3',5,{30,1,1,14,1,1,30}},
  {'4',5,{2,6,10,18,31,2,2}},
  {'5',5,{31,16,16,30,1,1,30}},
  {'6',5,{14,16,16,30,17,17,14}},
  {'7',5,{31,1,2,4,4,4,4}},
  {'8',5,{14,17,17,14,17,17,14}},
  {'9',5,{14,17,17,15,1,1,14}},
  {'*',3,{2,5,2,0,0,0,0}},
  {'%',5,{24,25,2,4,8,19,3}},
  {'.',2,{0,0,0,0,0,3,3}},
  {':',2,{0,3,3,0,3,3,0}},
  {'-',4,{0,0,0,15,0,0,0}},
  {'/',5,{1,1,2,4,8,16,16}},
  {'~',3,{0,0,7,1,2,4,7}},
  {'p',4,{0,0,14,9,14,8,8}},
  {'m',5,{0,0,26,21,21,21,21}},
  {'g',4,{0,0,7,9,7,1,14}},
  {'k',4,{8,8,9,10,12,10,9}},
  {'h',4,{8,8,14,9,9,9,9}},
  {' ',2,{0,0,0,0,0,0,0}},
};
inline const Glyph& glyph(char ch){
  for(const auto& g:alphabet)if(g.ch==ch)return g;
  return alphabet[sizeof(alphabet)/sizeof(*alphabet)-1];
}
inline int width(std::string_view s){
  int w=0;
  for(char ch:s)w+=glyph(ch).width+1;
  return w?w-1:0;
}
inline void text(Panel &c,std::string_view s,int x,int y,uint32_t ink,int scale=1,int maxWidth=156){
  int w=width(s);
  if(!w)return;
  scale=std::max(1,std::min(scale,maxWidth/w));
  x-=w*scale/2;
  uint32_t ramp[7];
  for(int j=0;j<7;++j)ramp[j]=j?Panel::blend(ink,0x21334a,std::max(0,j-3)*.06f):Panel::blend(ink,cream,.14f);
  for(char ch:s){
    const Glyph& g=glyph(ch);
    for(int j=0;j<7;++j)for(int i=0;i<g.width;++i)
      if(g.rows[j]&(1<<(g.width-1-i)))c.box(x+i*scale,y+j*scale,scale,scale,ramp[j]);
    x+=(g.width+1)*scale;
  }
}
inline void title(Panel &c,std::string_view label,int y){
  text(c,label,80,y,ice,2);
  const int span=75-width(label);
  for(int i=3;i<span;++i){
    const auto ink=Panel::blend(0x132b46,ice,.64f*i/span);
    c.dot(i,y+6,ink);c.dot(159-i,y+6,ink);
  }
}
inline void field(Panel &c,bool air){
  static constexpr uint8_t fade[129]={255,222,209,199,190,183,177,171,166,161,156,152,147,143,140,136,133,129,126,123,120,117,114,112,109,106,104,101,99,97,94,92,90,88,86,84,82,80,78,76,75,73,71,70,68,66,65,63,62,60,59,57,56,54,53,52,50,49,48,46,45,44,43,42,40,39,38,37,36,35,34,33,32,31,30,29,28,27,26,25,24,24,23,22,21,20,20,19,18,17,17,16,15,14,14,13,13,12,11,11,10,10,9,8,8,7,7,6,6,5,5,5,4,4,3,3,3,2,2,2,1,1,1,1,1,0,0,0,0};
  uint32_t tones[129];
  for(int i=0;i<129;++i)tones[i]=Panel::pack(Panel::blend(0x040a15,air?0x133253:0x16315b,fade[i]/255.f));
  for(int y=0;y<120;++y){
    const int yy=(y-51)*(y-51)*26;
    auto row=c.pixels+y*160;
    for(int x=0;x<80;++x){
      const int xx=159-2*x;
      row[x]=row[159-x]=tones[std::min(128,(yy+3*xx*xx)>>10)];
    }
  }
}
inline void disc(Panel &c,int x,int y,int r,uint32_t ink){
  int dx=r;
  for(int dy=0;dy<=r;++dy){
    while(dx*dx+dy*dy>r*r+r/2)--dx;
    c.box(x-dx,y+dy,2*dx+1,1,ink);
    if(dy)c.box(x-dx,y-dy,2*dx+1,1,ink);
  }
}
inline void energy(Panel &c,int x,int y,float t,uint32_t color,int scale=1){
  for(int k=0;k<3;++k){
    const int len=(12+ir(3*sinf(t*tau/3+k)))*scale;
    c.box(x,y+k*4*scale,len+1,scale,color);
    if(k==1)for(int j=1;j<=2*scale;++j)c.box(x+len+j,y+k*4*scale-j,1,scale,color);
  }
}
inline void shine(Panel &c,int x,int y,float t){
  const float k=.5f+.5f*sinf(t*tau/3);
  for(int r=1;r<=ir(k*3);++r){
    const auto ink=Panel::blend(0x153553,gold,k*(4-r)/4);
    c.dot(x-r,y,ink);c.dot(x+r,y,ink);c.dot(x,y-r,ink);c.dot(x,y+r,ink);
  }
  c.dot(x,y,Panel::blend(0x4387a5,gold,k));
}
inline std::string_view label(std::string_view kind,bool night){
  if(kind=="partlycloudy")return night?"MOONLIGHT":"PARTLY";
  if(kind=="clear-night"||kind=="sunny")return night||kind=="clear-night"?"CLEAR":"SUNNY";
  if(kind=="cloudy")return "CLOUDY";
  if(kind=="rainy")return "RAINY";
  if(kind=="pouring")return "POURING";
  if(kind=="lightning"||kind=="lightning-rainy")return "STORM";
  if(kind=="windy"||kind=="windy-variant")return "WINDY";
  if(kind=="snowy")return "SNOWY";
  if(kind=="snowy-rainy")return "SLEET";
  if(kind=="hail")return "HAIL";
  if(kind=="fog")return "FOG";
  if(kind=="exceptional")return "WARNING";
  return "NO DATA";
}
inline void symbol(Panel &c,int x,int y,std::string_view kind,bool night,float t,float k){
  int thick=ir(k);
  auto ball=[&](int u,int v,int r,uint32_t ink){disc(c,x+ir(u*k),y+ir(v*k),ir(r*k),ink);};
  auto stroke=[&](int u,int v,int a,int b,uint32_t ink){
    const int dx=ir(a*k)-ir(u*k),dy=ir(b*k)-ir(v*k),n=std::max(1,std::max(abs(dx),abs(dy)));
    for(int j=0;j<=n;++j)c.box(x+ir(u*k)+ir(float(j*dx)/n),y+ir(v*k)+ir(float(j*dy)/n),thick,thick,ink);
  };
  if(label(kind,night)=="NO DATA"){text(c,"--",x,y-4*thick,slate,thick);return;}
  if(kind=="exceptional"){
    const auto glow=Panel::blend(coral,gold,.5f+.5f*sinf(t*tau));
    for(int j=0;j<=ir(26*k);++j){
      int dx=(15*j+10)/26;
      c.box(x-dx,y-ir(14*k)+j,dx*2+1,1,glow);
      if(j>=ir(4*k)&&j<=ir(24*k)){
        dx=ir((j-4*k)*.55f);
        c.box(x-dx,y-ir(14*k)+j,dx*2+1,1,0x70231f);
      }
    }
    c.box(x-thick,y-ir(5*k),2*thick+1,ir(8*k),cream);ball(0,7,1,cream);return;
  }
  if(kind=="clear-night" || (night && kind=="sunny")){
    ball(0,-1,10,ice);ball(5,-4,9,0x0e2038);shine(c,x+ir(9*k),y+ir(5*k),t);return;
  }
  if(kind=="partlycloudy" && night){
    ball(-5,-5,9,ice);ball(-1,-8,8,0x0e2038);shine(c,x+ir(7*k),y-ir(11*k),t);
  }else if(kind=="sunny"||kind=="partlycloudy"){
    const bool clear=kind=="sunny";
    int u=clear?0:-5,v=clear?-1:-3,reach=clear?13:11;
    for(int j=0;j<8;++j){
      float a=t*tau/24+j*tau/8,h=cosf(a),b=sinf(a);
      stroke(u+ir(10*h),v+ir(10*b),u+ir(reach*h),v+ir(reach*b),gold);
    }
    ball(u,v,8,0xff912a);ball(u,v-1,7,0xffd344);ball(u-1,v-2,5,0xffed86);
    if(clear)return;
  }
  if(kind=="windy"||kind=="windy-variant"){
    energy(c,x-ir(8*k),y-ir(6*k),t,aqua,thick);
    energy(c,x-ir(11*k),y+ir(7*k),t+.5f,ice,thick);
    if(kind=="windy")return;
  }
  const int offset=ir(sinf(t*tau/6));
  for(int j=1;j>=0;--j){
    uint32_t ink=j?0x4084bd:0x9ccfea;
    ball(offset-9,j+1,5,ink);ball(offset-2,j-2,7,ink);ball(offset+5,j,6,ink);ball(offset+10,j+2,4,ink);
    c.box(x+ir((offset-9)*k),y+ir((j+1)*k),ir(19*k)+1,ir(4*k)+1,ink);
  }
  ball(offset-9,0,4,ice);ball(offset-2,-3,6,ice);ball(offset+5,-1,5,ice);
  stroke(offset-4,-7,offset-1,-8,cream);
  if(kind=="lightning"||kind=="lightning-rainy"){
    constexpr int8_t ranges[][2]={{-1,4},{-2,4},{-2,3},{-3,3},{-3,2},{-4,2},{-4,5},{-5,4},
      {-5,3},{-1,2},{-2,1},{-2,0},{-3,-1},{-3,-2},{-4,-3},{-4,-4}};
    for(int j=0;j<16;++j){
      int left=ir(ranges[j][0]*k),right=ir(ranges[j][1]*k);
      c.box(x+left,y+ir((j+2)*k),right-left+1,thick,gold);
    }
  }
  if(kind=="rainy"||kind=="pouring"||kind=="lightning-rainy"||kind=="snowy"||kind=="snowy-rainy"||kind=="hail"){
    for(int i=-2;i<=2;++i){
      if(kind=="lightning-rainy" && abs(i)<2)continue;
      float f=t*(kind=="pouring"?2.f:1.f)+i*.38f;
      int u=i*5,v=8+ir(6*(f-floorf(f)));
      if(kind=="snowy"||kind=="hail"||(kind=="snowy-rainy"&&i%2))ball(u,v,1,ice);
      else stroke(u,v,u-1,v+2,aqua);
    }
  }
  if(kind=="fog"){stroke(-10,9,8,9,ice);stroke(-8,13,10,13,ice);}
}
inline void temperature(Panel &c,int x,int y,float value,bool unit,int w){
  const bool valid=value>=-90 && value<=90;
  char buf[12];
  if(valid)snprintf(buf,sizeof(buf),"%d*%s",ir(value),unit?"C":"");
  else snprintf(buf,sizeof(buf),"--*%s",unit?"C":"");
  text(c,buf,x,y,!valid?slate:value<0?aqua:gold,unit?3:2,w);
}
} // namespace wide_detail

inline void weatherCard(Panel &c,uint32_t ms,std::string_view current,float temp,float wind,
                        const crew::forecast::Page &page){
  using namespace wide_detail;
  const float t=(ms%24000)*.001f;
  field(c,false);
  char buf[16];
  if(wind>=0&&wind<999)snprintf(buf,sizeof(buf),"%d km/h",ir(wind));
  else snprintf(buf,sizeof(buf),"-- km/h");
  if(!page.any){
    title(c,label(current,page.night),5);
    symbol(c,80,48,current,page.night,t,1.7f);
    temperature(c,80,81,temp,true,152);
    energy(c,41,108,t,aqua);
    text(c,buf,92,109,aqua);
    return;
  }
  symbol(c,37,26,current,page.night,t,1.6f);
  text(c,"NOW",111,4,mint);
  temperature(c,111,16,temp,true,87);
  text(c,buf,111,43,aqua);
  for(int i=0;i<3;++i){
    const auto& col=page.cols[i];
    int x=27+53*i;
    const auto ink=col.day==page.cols[0].day?aqua:0xb3b0ff;
    const auto rule=Panel::blend(dim,ink,.36f);
    if(i)c.box(x-27,65,1,51,dim);
    c.box(x-22,59,11,1,rule);c.box(x+12,59,11,1,rule);
    text(c,col.weekday(),x,56,ink);
    snprintf(buf,sizeof(buf),"%02d:00",col.hour);
    text(c,buf,x,66,ice);
    const char* kind=col.sample.condition;
    symbol(c,x,87,kind?kind:"",col.night,t+i,.89f);
    temperature(c,x,105,kind?col.sample.tenths*.1f:NAN,false,50);
  }
}

inline void airCard(Panel &c,uint32_t ms,int ppm,int temp10,int humidity,int limit){
  using namespace wide_detail;
  const float t=(ms%3000)*.001f;
  const bool valid=ppm>0 && ppm<=50000, known=valid && limit>=400 && limit<=5000;
  const uint32_t ink=known?(ppm<=limit?mint:coral):slate;
  field(c,true);
  title(c,"AIR CHECK",4);
  text(c,"CO~  ppm",80,25,ink);
  energy(c,23,24,t,ink);energy(c,120,24,t+1,ink);
  char buf[16];
  if(valid)snprintf(buf,sizeof(buf),"%d",ppm);
  else snprintf(buf,sizeof(buf),"---");
  text(c,buf,80,38,ink,4);
  for(int j=0;j<26;++j){
    uint32_t hue=j<13?mint:j<19?gold:coral;
    c.box(15+5*j,73,4,4,known?Panel::blend(dim,hue,.7f):dim);
  }
  if(known){
    const int x=17+std::min(125,(ppm*63+limit/2)/limit);
    for(int i=0;i<3;++i)c.box(x-2+i,69+i,5-2*i,1,cream);
  }
  c.box(80,82,1,34,dim);
  c.box(37,82,7,13,0xffdc8d);c.box(38,81,5,1,0xffdc8d);
  disc(c,40,95,5,gold);disc(c,40,95,3,coral);c.box(39,86,2,11,coral);
  for(int y:{84,87,90})c.box(46,y,3,1,gold);
  for(int j=0;j<=10;++j){int w=(j*6+5)/10;c.box(120-w,81+j,w*2+1,1,aqua);}
  disc(c,120,93,6,aqua);
  c.box(116,93,2,3,cream);c.box(117,95,2,2,cream);c.box(119,96,2,2,cream);
  const bool room=temp10>-600 && temp10<700;
  if(room)snprintf(buf,sizeof(buf),"%s%d.%d*C",temp10<0?"-":"",abs(temp10)/10,abs(temp10)%10);
  else snprintf(buf,sizeof(buf),"--.-*C");
  text(c,buf,40,104,room?gold:slate,2,76);
  const bool rh=humidity>=0&&humidity<=100;
  if(rh)snprintf(buf,sizeof(buf),"%d%%",humidity);
  else snprintf(buf,sizeof(buf),"--%%");
  text(c,buf,120,104,rh?aqua:slate,2,76);
}
} // namespace pixel
