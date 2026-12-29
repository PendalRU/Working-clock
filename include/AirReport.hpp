#pragma once
#include "NoticeArt.hpp"

namespace crew {
namespace air_art {

// Five columns, seven rows. The narrow subscript and degree mark are drawn
// separately to keep the longest signed temperature clear of its icon.
inline void glyph(Canvas &c,int x,int y,int index,Ink ink,int scale=1) {
  static constexpr uint8_t rows[][7]={
    {14,17,17,17,17,17,14}, {4,12,4,4,4,4,14}, {14,17,1,2,4,8,31},
    {30,1,1,14,1,1,30}, {2,6,10,18,31,2,2}, {31,16,16,30,1,1,30},
    {14,16,16,30,17,17,14}, {31,1,2,4,4,4,4}, {14,17,17,14,17,17,14},
    {14,17,17,15,1,1,14}, {0,0,0,31,0,0,0}, // dash
    {15,16,16,16,16,16,15}, {24,25,2,4,8,19,3} // C and %
  };
  for(int j=0;j<7;++j)for(int i=0;i<5;++i)
    if(rows[index][j]&(16>>i))c.box(x+i*scale,y+j*scale,scale,scale,ink);
}

// Render right to left without an intermediate text buffer.
inline void number(Canvas &c,int value,int x,int y,int digits,Ink ink,int scale=1) {
  for(int i=digits-1;i>=0;--i) {
    glyph(c,x+i*6*scale,y,value<0?10:value%10,ink,scale);
    if(value>=0)value/=10;
  }
}
} // namespace air_art

inline void drawAirReport(Canvas &canvas,uint32_t elapsedMs,int ppm,int temp10,int humidity,int limit) {
  using air_art::glyph;
  using air_art::number;
  for(auto &pixel:canvas.pixels)pixel=0;
  notice_art::Scene s{canvas,elapsedMs};
  const bool gas=ppm>=1 && ppm<=50000;
  const bool temp=temp10>=-599 && temp10<=699;
  const bool rh=humidity>=0 && humidity<=100;
  const bool threshold=limit>=400 && limit<=5000;
  constexpr Ink gray=0x9caec7,hot=0xffb354,water=0x68ddff;
  const Ink level=(!gas || !threshold)?gray:ppm>limit?0xff653b:0x50f1b1;
  s.title("AIR CHECK",0xc6e8ff,1);

  // CO2 with a subscript 2 and lowercase ppm.
  glyph(canvas,14,10,11,level);
  glyph(canvas,20,10,0,level);
  s.rect(26,12,3,1,level);s.p(28,13,level);s.p(27,14,level);
  s.p(26,15,level);s.rect(26,16,3,1,level);
  for(int x:{35,40}){
    s.rect(x,10,1,7,gray);s.rect(x,10,3,1,gray);
    s.rect(x+3,11,1,3,gray);s.rect(x,14,3,1,gray);
  }
  s.rect(45,10,4,1,gray);
  for(int x:{45,47,49})s.rect(x,11,1,4,gray);
  // Matching breeze trails, outside the label and away from the numbers.
  for(int j=0;j<3;++j) {
    int length=6+notice_art::Scene::ir(2*s.wave(2600,530*j));
    for(int i=0;i<length;++i){
      Ink dot=shade(level,180-15*i);
      s.p(10-i,11+2*j,dot);s.p(53+i,11+2*j,dot);
    }
  }
  int places=gas?1:3;
  if(gas)for(int n=ppm;n>=10;n/=10)++places;
  number(canvas,gas?ppm:-1,33-6*places,19,places,level,2);
  s.rect(6,35,52,1,0x1b3750);

  // Thermometer and temperature, including sub-zero readings down to -59.9.
  s.rect(9,38,5,8,0xeb9440);s.rect(10,37,3,9,0xffdb8b);
  s.rect(11,38,1,7,0x692c30);s.disc(11,46,3,0xffcd6b);
  s.disc(11,46,2,0xf14b2d);s.rect(11,40,1,6,0xf14b2d);
  s.p(10,45,0xffede0);
  for(int y:{38,41,44})s.rect(15,y,2,1,0xb36a31);
  Ink ti=temp?hot:gray;
  int degrees=temp?abs(temp10)/10:-1;
  int count=degrees>=10 || !temp?2:1;
  if(temp && temp10<0)glyph(canvas,37-6*(count+1),40,10,ti);
  number(canvas,degrees,37-6*count,40,count,ti);
  s.rect(37,45,2,2,ti);
  glyph(canvas,40,40,temp?abs(temp10)%10:10,ti);
  s.rect(47,39,3,3,ti);s.p(48,40,0);
  glyph(canvas,51,40,11,ti);

  // Droplet, glint and relative humidity.
  for(int j=0;j<11;++j) {
    constexpr int half[]={0,1,1,2,3,4,4,4,4,3,2};
    s.rect(11-half[j],51+j,2*half[j]+1,1,j<6?0x4abdf0:0x1275cf);
  }
  s.rect(8,57,1,2,0xbff6ff);s.p(9,59,0x80e7ff);
  s.rect(10,61,3,1,0x48ceff);
  Ink hi=rh?water:gray;
  int digits=!rh?2:humidity==100?3:humidity>=10?2:1;
  number(canvas,rh?humidity:-1,44-6*digits,53,digits,hi);
  glyph(canvas,46,53,12,hi);
}
} // namespace crew
