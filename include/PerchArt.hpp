#pragma once
#include "Crew64.hpp"

namespace crew::city {
// Draw before the sky. The origin is the centre of the perch, one row above
// the lit bar. The top perch overlaps part of the calendar.
inline void drawBird(Canvas& c, int species, float centerX, int feetY, bool right,
                     bool airborne, uint32_t ageMs, int opacity=256, bool label=false) {
  if(!(centerX>-6 && centerX<69) || feetY<0 || feetY>70 || opacity<=0)return;
  if(opacity>256)opacity=256;
  struct Plumage {
    Ink crown, cheek, breast, belly, wing, stripe, tail, beak, feet;
  };
  static constexpr Plumage colors[]={
    // Blue tit, European robin, rock pigeon.
    {0x449dff,0xe3fbff,0xffcf27,0xffef67,0x2364bd,0x83dcff,0x478fe5,0xffb543,0xd78e55},
    {0xb87544,0xff712e,0xff4821,0xffddb5,0x9d482e,0xe69d61,0xc17a42,0xffd457,0xf2a36f},
    {0x92a6de,0xc0cef3,0x16c6ac,0xe0dfff,0x7980bd,0x383c76,0x7178b0,0xffad81,0xff7070}
  };
  if(unsigned(species)>=3)species=0;
  const Plumage& p=colors[species];
  Ink art[8][11]{};
  auto dot=[&](int x,int up,Ink color){art[up][5+x]=color;};
  const unsigned flick=ageMs%(2170+species*487);
  const bool wag=flick>1400 && (flick<1640 || (species==0 && flick>1720 && flick<1860));
  const unsigned nod=ageMs%(4950+species*657);
  const bool dip=!airborne && nod>2780 && nod<3110;
  const bool blink=!airborne && ageMs%(3480+species*233)<115 && ageMs>120;
  constexpr int chest=3;
  if(airborne) {
    // Tuck the feet, stretch the body and fan the tail.
    dot(-5,chest+1,p.tail);dot(-4,chest+1,p.tail);dot(-4,chest,p.stripe);
    for(int x=-3;x<=3;++x)dot(x,chest,x<1?p.wing:p.breast);
    for(int x=-1;x<=2;++x)dot(x,chest-1,x==2?p.breast:p.belly);
    if(species==2){dot(-5,chest,p.tail);dot(1,chest,p.belly);}
    // Upstroke, glide, downstroke, recovery. The pigeon beats more slowly.
    const unsigned beat=ageMs/(78+species*17)%4;
    for(int i=0;i<4;++i){
      int up=beat==1?1:0;
      if(beat==0)up=i+1;
      if(beat==2)up=-i;
      dot(-i,chest+up,i==3?p.tail:p.wing);
      dot(1-i,chest+up,i==1?p.stripe:p.wing);
      if(i==2 || (i==3 && species==2))dot(-i-1,chest+up,p.tail);
    }
    if(beat==0)dot(-1,chest+1,p.wing);
  }else{
    dot(-1,0,p.feet);dot(1,0,p.feet);
    // Short, upturned robin tail and longer, downward sweeping blue tit tail.
    const int tail=species==1?2:1;
    dot(-3,tail+wag,p.tail);dot(-2,tail,species==2?p.tail:p.wing);
    for(int x=-1;x<=1;++x)dot(x,1,p.belly);
    dot(-1,2,p.wing);dot(0,2,p.breast);dot(1,2,p.breast);
    dot(-2,2,p.wing);dot(-1,3,p.wing);dot(0,3,p.wing);
    dot(-1,species==1?3:2,p.stripe);
    dot(1,3,p.breast);dot(2,3,p.breast);
    if(species==1){dot(2,2,p.breast);if(!dip)dot(-1,4,p.crown);}
    if(species==2){dot(2,2,p.belly);dot(1,2,p.belly);dot(0,4,0x8551be);
                   dot(1,4,p.breast);dot(2,4,p.breast);}
    if(species==0){dot(1,3,p.cheek);dot(2,3,p.cheek);}
  }
  const int eyeX=airborne?2:1;
  const int eyeY=chest+1+(!airborne && species==2)-dip;
  dot(eyeX,eyeY+1,p.crown);dot(eyeX+1,eyeY+1,p.crown);
  if(species==0)dot(eyeX-1,eyeY+1,p.crown);
  dot(eyeX-1,eyeY,species==1?p.crown:p.cheek);
  dot(eyeX,eyeY,blink?p.stripe:0x100d21);
  dot(eyeX+1,eyeY,p.cheek);dot(eyeX+2,eyeY-dip,p.beak);

  // Blend over the calendar with the actual coverage of each sample. Below
  // the header all lit pixels, including workers and digits, stay in front.
  const int base=airborne?int(floorf(centerX)):int(lroundf(centerX));
  const int frac=airborne?int((centerX-base)*256+.5f):0;
  // Separate pale feathers from pale date lettering. Only dim the
  // neighbouring ink on the header, never the whole bounding box.
  if(!airborne && feetY<14){
    for(int row=0;row<8;++row)for(int i=1;i<10;++i){
      int x=base+i-5,y=feetY-row;
      if(unsigned(x)>=64 || unsigned(y)>=digitTop || (label && y<5))continue;
      int k=right?i:10-i;
      if(!art[row][k] && (art[row][k-1] || art[row][k+1] ||
          (row && art[row-1][k]) || (row<7 && art[row+1][k])))
        c.dot(x,y,shade(c.pixels[64*y+x],53));
    }
  }
  for(int row=0;row<8;++row){
    const int y=feetY-row;
    if(unsigned(y)>=64)continue;
    Ink prior=0;
    for(int i=0;i<=11;++i){
      const int x=base+i-5;
      const Ink now=i==11?0:art[row][right?i:10-i];
      if((now || prior) && unsigned(x)<64 && ((y<digitTop && !(label && y<5)) || !c.pixels[y*64+x])){
        const Ink bg=c.pixels[y*64+x];
        const int a=prior?frac*opacity:0, b=now?(256-frac)*opacity:0;
        Ink ink=0;
        for(int s:{0,8,16}){
          const unsigned v=((prior>>s)&255)*a+((now>>s)&255)*b+((bg>>s)&255)*(65536-a-b);
          ink|=((v+32768)>>16)<<s;
        }
        c.dot(x,y,ink);
      }
      prior=now;
    }
  }
}
}  // namespace crew::city
