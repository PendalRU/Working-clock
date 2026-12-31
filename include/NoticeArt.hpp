#pragma once
#include "Crew64.hpp"

namespace crew {
namespace notice_art {

// All phases derive from elapsed time so a delayed frame never stalls a scene.
struct Scene {
  Canvas &c;
  uint32_t t;
  static constexpr float tau=6.283185307f;
  float wave(int period,int offset=0) const {
    return sinf(tau*((t%period+offset)%period)/period);
  }
  static int ir(float n) {return int(lroundf(n));}
  void p(int x,int y,Ink ink) {c.dot(x,y,ink);}
  void rect(int x,int y,int w,int h,Ink ink) {c.box(x,y,w,h,ink);}
  void disc(int x,int y,int r,Ink ink) {
    for(int j=-r;j<=r;++j) {
      int w=int(sqrtf(float(r*r+r/2-j*j)));
      rect(x-w,y+j,2*w+1,1,ink);
    }
  }
  void spark(int x,int y,Ink ink,int phase) {
    float a=wave(2400,phase);
    p(x,y,shade(ink,185+ir(68*a)));
    if(a>-.4f) {
      Ink arm=shade(ink,85+ir(100*a));
      for(int d:{-1,1}) {p(x+d,y,arm);p(x,y+d,arm);}
    }
  }
  // Five columns per letter, with a shorter word space.
  void word(const char *text,int x,int y,Ink ink) {
    static constexpr uint8_t letters[][7]={
      {14,17,17,31,17,17,17}, {30,17,17,17,17,17,30}, // A D
      {31,16,16,30,16,16,31}, {14,17,16,23,17,17,14}, // E G
      {17,17,17,31,17,17,17}, {14,4,4,4,4,4,14}, // H I
      {17,18,20,24,20,18,17}, {16,16,16,16,16,16,31}, // K L
      {17,27,21,21,17,17,17}, {17,25,25,21,19,19,17}, // M N
      {14,17,17,17,17,17,14}, {30,17,17,30,20,18,17}, // O R
      {15,16,16,14,1,1,30}, {31,4,4,4,4,4,4}, // S T
      {17,17,17,17,17,17,14}, {17,17,17,21,21,21,10}, // U W
      {15,16,16,16,16,16,15}, {17,17,10,4,4,4,4}, // C Y
      {30,17,17,30,16,16,16}, {30,17,17,30,17,17,30}, // P B
      {31,16,16,30,16,16,16}, {17,17,10,4,10,17,17}, // F X
      {31,1,2,4,8,16,31}, {17,17,17,17,17,10,4} // Z V
    };
    constexpr const char *alphabet="ADEGHIKLMNORSTUWCYPBFXZV";
    for(;*text;++text) {
      if(*text==' '){x+=3;continue;}
      int n=0;
      while(alphabet[n] && alphabet[n]!=*text)++n;
      if(alphabet[n])for(int j=0;j<7;++j)for(int i=0;i<5;++i)
        if(letters[n][j]&(16>>i))p(x+i,y+j,ink);
      x+=6;
    }
  }

  void title(const char *text,Ink ink,int y=54) {
    int width=-1;
    for(const char *s=text;*s;++s)width+=*s==' '?3:6;
    int x=(65-width)/2;
    for(int i=0;i<x-4;++i) {
      Ink accent=shade(ink,35+90*i/x);
      p(i+1,y+3,accent);p(62-i,y+3,accent);
    }
    word(text,x,y,ink);
  }

  void badge(bool good) {
    constexpr int x=49,y=39;
    const Ink edge=good?0x4effae:0xff9b3b;
    disc(x,y,11,0x02070e);
    disc(x,y,10,edge);
    disc(x,y,9,good?0x075546:0xa5241e);
    if(good) {
      const int tip=(t/95)%34;
      for(int i=0;i<12;++i) {
        int dy=i<4?i-1:7-i;
        Ink ink=abs(tip-i)<=1?0xffffff:0xbcffca;
        rect(x-6+i,y+dy-1,2,3,ink);
      }
    } else {
      rect(x-1,y-6,3,8,0xffedad);
      rect(x-1,y+4,3,3,0xffedad);
    }
    spark(x+7,y-7,edge,0);
  }

  void air(bool good) {
    const Ink rim=good?0x53eab6:0xff8434,side=good?0x197970:0xaf3624;
    // Window casing and sill.
    rect(12,6,40,39,side);
    rect(13,5,38,38,rim);
    rect(15,7,34,36,0x0e2438);
    rect(8,44,48,3,side);rect(7,43,50,2,rim);
    rect(10,47,44,1,0x253052);
    // A clipped landscape, with clouds drifting behind the sun.
    for(int x=17;x<47;++x) {
      for(int y=9;y<42;++y) {
        Ink sky=Canvas::blend(good?0x093d80:0x452354,good?0x42c8d6:0xeb692e,(y-9)/33.f);
        int dx=(x-17+65-int(t%13000)*50/13000)%50-7;
        if(abs(dx)<=6 && y>=17-(abs(dx)<=2?3:1) && y<=18)
          sky=good?0x97e4f2:0xb27983;
        if((x-39)*(x-39)+(y-16)*(y-16)<=18)sky=good?0xffdd59:0xff9340;
        if(y>=26+abs(x-27)/2 || y>=28+abs(x-42)/2)
          sky=good?0x187c87:0x683664;
        if(y>=37-abs(x-35)/3)sky=good?0x085247:0x36234a;
        p(x,y,sky);
      }
    }
    for(int x:{20,24,40,44}) {
      int top=31-(x%3)*2;
      for(int i=0;i<10;++i)rect(x-i/4,top+i,1+2*(i/4),1,good?0x0c433d:0x291e36);
    }
    // Perspective wings. A light breeze slowly moves the free edges.
    for(int d:{-1,1}) {
      int span=9+ir(1.3f*wave(5100,d<0?0:900));
      for(int i=0;i<=span;++i) {
        int x=(d<0?13:50)+d*i, slant=4*i/span;
        rect(x,7-slant,1,35+slant*2,side);
        if(i>1 && i<span-1) {
          rect(x,10-slant,1,29+slant*2,good?0x144769:0x4c263f);
          rect(x,23,1,2,side);
          rect(x,11-slant,1,3,good?0x276d8c:0x74324a);
        }
        p(x,7-slant,rim);p(x,41+slant,rim);
        if(i==span)rect(x,7-slant,1,35+slant*2,rim);
      }
    }
    // Three separate curling gusts, travelling out through the left sash.
    for(int k=0;k<3;++k) {
      int x0=39-int((t+1100*k)%3200)*52/3200;
      for(int i=0;i<=17;++i) {
        int x=x0+i;
        if(x<1 || x>45)continue;
        int y=21+6*k+ir(1.6f*sinf(.31f*i+.6f*k))+ir(wave(3100,500*k));
        Ink ink=shade(good?0xafffe8:0xa9f5ff,244-i*10);
        rect(x,y,1,i<11?2:1,ink);
      }
    }
    badge(good);
    title(good?"AIR OK":"AIR OUT",good?0x63ffb7:0xffac47);
  }

  void washer(bool done,bool dry=false) {
    rect(16,44,5,4,0x345373);rect(42,44,5,4,0x345373);
    rect(15,4,34,42,0x395376);rect(13,6,38,38,0x395376);
    rect(14,5,35,39,0x7094b6);rect(16,4,31,40,0x7094b6);
    rect(14,6,2,36,0xa7d7e8);rect(16,4,31,2,0xbbefff);
    rect(16,7,31,7,0x253755);rect(16,15,32,1,0x405e83);
    rect(17,8,10,4,0x6993b5);rect(20,10,5,1,0x142040);
    disc(32,10,2,0xbcf4ff);p(33,9,0x165873);
    for(int i=0;i<3;++i)rect(38+3*i,9,2,3,done?0x4df896:((t/540)%3==unsigned(i)?0x72edff:0x326282));
    // Drum with turning lifters and a separate, rolling waterline.
    const float spin=tau*(t%2800)/2800.f;
    disc(31,30,13,0x20385d);disc(31,30,12,0xb8deea);
    if(dry) {
      // A warm drum, tumbling shirt and streams of warm air.
      disc(31,30,10,0x71293a);
      disc(31,30,9,0xc65829);
      int x=31+ir(1.7f*cosf(spin)),y=30+ir(1.6f*sinf(spin));
      rect(x-4,y-5,9,11,0xfba143);
      rect(x-6,y-4,13,4,0xffe6a1);
      rect(x-4,y-5,9,9,0xffd571);
      rect(x-2,y-5,5,1,0x71293a);rect(x-1,y-4,3,1,0x71293a);
      rect(x-4,y+2,9,1,0xf98b34);
      for(int i=0;i<4;++i) {
        int age=(t+630*i)%2400;
        int x0=i<2?5+5*i:53+5*(i-2);
        for(int j=0;j<12;++j) {
          int y0=31-age/100+j;
          if(y0<9 || y0>39)continue;
          int dx=ir(1.4f*sinf(j*.46f+spin));
          rect(x0+dx,y0,2,1,shade(0xff9641,235-13*abs(j-5)));
        }
      }
    } else {
      disc(31,30,10,0x11223f);
      for(int i=0;i<3;++i) {
        float a=spin+tau*i/3;
        disc(31+ir(7*cosf(a)),30+ir(7*sinf(a)),2,0x356288);
      }
      for(int i=-10;i<=10;++i) {
        int line=ir(1.7f*sinf(.39f*i+spin*2.f))+(done?2:0);
        for(int j=line;j<=10;++j)if(i*i+j*j<=105)
          p(31+i,30+j,j==line?0xacffff:(j<line+3?0x22bddd:0x1265b8));
      }
      rect(41,28,2,5,0x486684);
      for(int i=0;i<6;++i) {
        int age=(t+713*i)%3700;
        int x=(i%2?7:56)+ir(2*wave(2300,i*217)),y=37-30*age/3700;
        int r=age>3000?1:2+(i%3==0);
        disc(x,y,r,0x54bedb);disc(x,y,r-1,0x102640);p(x-1,y-r+1,0xe2ffff);
      }
    }
    if(done)badge(true);
    title(dry?"DRY DONE":done?"WASH DONE":"WASHING",done?0x70ffc4:0x6adeff);
  }

  void door() {
    // Pool of light on the doorstep. The latch swings along with the leaf.
    for(int i=0;i<6;++i)rect(17-2*i,44+i,27+4*i,1,shade(0xff9239,154-18*i));
    rect(15,5,31,40,0x5a2a3c);
    rect(16,4,29,40,0xb55339);
    rect(18,6,25,38,0xffa442);
    for(int y=8;y<44;++y)rect(20,y,21,1,Canvas::blend(0xffe57b,0xe06b2e,(y-8)/36.f));
    rect(15,44,31,2,0xfbb057);
    const int width=12+ir(4*wave(4200));
    for(int x=0;x<width;++x) {
      int dy=5*x/width;
      rect(20+x,7-dy,1,37+2*dy,0x111831);
      rect(20+x,8-dy,1,35+2*dy,x==width-1?0x21395d:0x356aa0);
      if(x>=2 && x<width-3){
        rect(20+x,12-dy,1,10+dy,0x1f4471);
        rect(20+x,12-dy,1,8+dy,0x2a5387);
        rect(20+x,29,1,10+dy,0x1f4471);
        rect(20+x,29,1,8+dy,0x2a5387);
      }
    }
    disc(17+width,26,2,0x18223d);disc(17+width,25,1,0xffda73);
    for(int i=0;i<3;++i) {
      int age=(t+700*i)%2100;
      int x=48+age/210;
      for(int j=-7;j<=7;++j)rect(x-abs(j)/3,18+j,2,1,shade(0xff9432,50+ir(192*sinf(3.14159265f*age/2100))));
    }
    badge(false);
    title("DOOR OPEN",0xffac47);
  }

  void doorbell() {
    // Two pulses light the push button and the window over the letter slot.
    const int ms=int(t%2800);
    const int age=ms<700?ms:ms-700;
    const float flash=1.f-ease(progress(age,100,620));
    const auto warm=Canvas::blend(0xf3853b,0xffed89,flash);
    rect(5,48,54,2,0x243450);
    rect(8,45,33,3,0x4e7395);rect(8,45,33,1,0x9cdbef);
    rect(11,5,27,40,0x36557e);rect(10,4,27,41,0x72afcb);
    rect(9,3,29,2,0xa6e6f4);
    rect(12,6,23,39,0x12223e);rect(13,7,21,37,0x2875bc);
    rect(13,7,1,37,0x459ad0);rect(33,7,1,37,0x1d4b8a);
    for(int x:{16,24}) {
      rect(x-1,10,9,13,0x123762);
      rect(x,11,7,4,warm);rect(x,16,7,5,shade(warm,218));
      rect(x,11,7,1,0xffecad);rect(x,16,7,1,warm);
      rect(x-1,31,9,11,0x164477);rect(x,32,7,9,0x2363a5);
      rect(x-1,42,9,1,0x4a9ddb);
    }
    rect(18,25,9,3,0x0b3457);rect(18,25,9,1,0xffbd4b);
    disc(30,28,2,0x183956);disc(30,27,1,0xffaa27);p(30,26,0xffffbf);
    // A little plant by the closed door, and a glowing button on the jamb.
    disc(7,38,4,0x117a64);disc(10,37,3,0x27bb74);disc(6,35,2,0x6ae890);
    rect(4,41,8,7,0xa03d34);rect(4,42,6,5,0xe66635);
    rect(3,40,10,3,0xff924e);rect(4,40,5,1,0xffd385);
    rect(43,32,11,13,0x305684);rect(42,31,11,13,0x80b9dc);
    rect(43,32,9,11,0x183659);
    disc(47,37,3,Canvas::blend(0xb22f44,0xffc763,flash));
    disc(47,37,2,Canvas::blend(0xfc5940,0xfffad0,flash));p(46,36,0xffdac7);
    rect(46,41,3,1,0x7dc7e7);

    // A pair of sound waves grows outwards behind the bell with each ring.
    for(int k=0;k<2;++k) {
      int a=age-210*k;
      if(a<0 || a>=490)continue;
      float alpha=1.f-ease(progress(a,85,490));
      for(int d:{-1,1})for(int i=-5;i<=5;++i){
        int dx=11+a/93-((abs(i)+1)*abs(i))/10;
        int x=46+d*dx, y=12+i;
        Ink bg=c.pixels[64*y+x];
        p(x,y,Canvas::blend(bg,0xffe083,alpha));
      }
    }

    // Damped swing about the suspension loop. Inverse mapping keeps the
    // flared rim continuous when the bell tilts. The clapper trails behind.
    float phase=tau*ms/700.f;
    float angle=.39f*sinf(phase)*(1.f-ease(progress(ms,900,2570)));
    float cs=cosf(angle),sn=sinf(angle);
    int clapper=46+ir(16*sn-2.8f*sinf(phase+.7f)*(1.f-ease(progress(ms,1000,2630))));
    disc(clapper,9+ir(16*cs),3,0x572138);
    disc(clapper,9+ir(16*cs),2,0xf5781b);
    static constexpr int radius[]={2,4,5,6,6,7,7,7,7,7,8,9,10,10,10};
    for(int y=4;y<=27;++y)for(int x=30;x<=62;++x) {
      int u=ir(cs*(x-46)-sn*(y-9)),v=ir(sn*(x-46)+cs*(y-9));
      if(v<0) {
        if(abs(u)<=2 && v>=-4 && (abs(u)==2 || v<=-3))p(x,y,0xffb630);
        continue;
      }
      if(v>14 || abs(u)>radius[v])continue;
      Ink color=u<-3?0xffdd52:u<3?0xffbc22:0xef7218;
      if(u==radius[v] || v==14)color=0xc24924;
      else if(v==12)color=0xffef83;
      else if(v==13)color=0xffa51b;
      else if(v==10)color=0xe6731c;
      else if(u==-radius[v] || (u==-4 && v>=3 && v<=7) || v==1)color=0xfff7a4;
      p(x,y,color);
    }
    for(int d:{-1,1}) {
      p(58+d,31,shade(0xffcd48,ir(244*flash)));
      p(58,31+d,shade(0xffcd48,ir(244*flash)));
    }
    p(58,31,Canvas::blend(0xae6228,0xfffbc4,flash));
    title("DOORBELL",0xffd262);
  }

  void home() {
    title("WELCOME",0xffd26d,2);
    title("HOME",0xffca59);
    spark(7,23,0xffce6e,700);spark(55,16,0x88d7ff,0);
    spark(57,30,0xffec94,1300);spark(16,15,0x8be4ff,1900);
    // A chimney, blue siding, warm eaves and stepped roof tiles.
    for(int k=0;k<3;++k) {
      int age=(t+900*k)%2700;
      int x=43+age/470+ir(wave(2000,450*k)),y=18-age/390;
      disc(x,y,1,shade(0x9ac4df,190-age/16));
    }
    rect(41,18,5,10,0x90403f);rect(40,17,7,2,0xeb7252);
    rect(8,48,48,2,0x154644);rect(16,29,32,19,0x285583);
    for(int y=32;y<48;y+=3)rect(16,y,32,1,0x24426a);
    for(int i=0;i<21;++i) {
      int y=13+i*3/4;
      for(int x:{31-i,32+i}) {
        if(i<16)rect(x,y+5,1,32-y-5,0x356595);
        rect(x,y+4,1,2,0x542644);
        rect(x,y,1,4,0xd64439);
        p(x,y,0xffb354);
        if(i%3==0)p(x,y+3,0xab2845);
      }
    }
    for(int d:{-1,1}) {
      const int x=d<0?18:38;
      float a=ease(progress(int(t%5200),d<0?300:1000,d<0?930:1650));
      a=1.f-(1.f-a)*ease(progress(int(t%5200),0,290));
      rect(x,34,8,9,0x142642);
      rect(x+1,35,6,6,Canvas::blend(0x526387,0xffda58,a));
      rect(x+1,37,6,1,0xa05d40);rect(x+4,35,1,6,0xa05d40);
      rect(x-1,42,10,1,0x86bcd5);
      int bx=d<0?12:51;
      disc(bx,44,4,0x12745a);disc(bx-d*4,46,3,0x1e9b65);
      p(bx,41,0x7de887);p(bx-d*4,44,0x71d366);
    }
    rect(28,34,8,14,0x132339);rect(29,35,6,13,0xae4a32);
    rect(30,36,4,4,0xffc867);p(33,43,0xffee8d);rect(26,48,12,2,0x91acc7);
    // A floating heart in the gable, with a bright catchlight.
    int top=22+ir(wave(2400));
    for(int i=0;i<6;++i) {
      int y=top+(i==0?2:i==1||i==5?1:0);
      for(int x:{31-i,32+i}) {
        rect(x,y-1,1,top+11-i-y,0x661a47);
        rect(x,y,1,top+9-i-y,0xff3763);
        p(x,y,0xff90a0);
      }
    }
    rect(28,top+1,2,1,0xffefdb);
  }
};
} // namespace notice_art

inline void drawNotice(Canvas &canvas,int kind,uint32_t elapsedMs) {
  for(auto &pixel:canvas.pixels)pixel=0;
  notice_art::Scene scene{canvas,elapsedMs};
  switch(kind) {
    case 1:case 2:scene.air(kind==2);break;
    case 3:case 5:scene.washer(kind==3);break;
    case 4:scene.home();break;
    case 6:scene.washer(true,true);break;
    case 7:scene.door();break;
    case 9:scene.doorbell();break;
  }
}
} // namespace crew
