#pragma once
#include "Panel.hpp"
#include "WideCards.hpp"

// Native, time-based versions of the quad128 Check scenes. The square artwork
// keeps its pixel aspect. Extend the background and title into the two gutters.
namespace pixel {
namespace notice_detail {
using namespace wide_detail;
using Color=uint32_t;
struct TapLog {
  uint32_t when[60]{};
  bool paired[60]{};
  uint32_t count=0,pairs=0;
};
inline TapLog taps;
inline float fract(float x){return x-floorf(x);}
inline Color mix(Color a,Color b,float s){return Panel::blend(a,b,s);}

struct Art {
  Panel& p;
  float t;
  void point(int x,int y,Color c){p.dot(x+16,y-2,c);}
  void rect(int a,int b,int x,int y,Color c){p.box(a+16,b-2,x-a+1,y-b+1,c);}
  void ball(int x,int y,int r,Color c){disc(p,x+16,y-2,r,c);}
  void line(int x,int y,int a,int b,Color c,int w=1){
    const int dx=abs(a-x),dy=-abs(b-y),h=a>x?1:-1,v=b>y?1:-1;
    int err=dx+dy;
    for(;;){
      p.box(x+16-w/2,y-2-w/2,w,w,c);
      if(x==a&&y==b)return;
      const int prev=2*err;
      if(prev>=dy){err+=dy;x+=h;}
      if(prev<=dx){err+=dx;y+=v;}
    }
  }
  void arc(int x,int y,int r,int a,int b,Color c,int w=2){
    float angle=a*tau/360,step=tau/360;
    float u=cosf(angle),v=sinf(angle),co=cosf(step),si=sinf(step);
    for(int j=a;j<=b;++j){
      for(int i=0;i<w;++i)point(x+ir((r-i)*u),y+ir((r-i)*v),c);
      float old=u;u=u*co-v*si;v=v*co+old*si;
    }
  }
  void frame(int a,int b,int x,int y,int r,Color c){
    // Pixel chamfers for radii 1 to 5.
    for(int j=b;j<=y;++j){
      int d=std::max(0,r-std::min(j-b,y-j));
      int trim=d==r?std::max(1,r-2):d>=3?2:d?1:0;
      rect(a+trim,j,x-trim,j,c);
    }
  }
  void spark(int x,int y,float phase,Color hue=cream){
    float k=(1+sinf(t*tau/3+phase))*.5f;
    for(int r=1;r<=ir(k*3);++r){
      auto ink=mix(0x153553,hue,k*(4-r)/4);
      point(x-r,y,ink);point(x+r,y,ink);point(x,y-r,ink);point(x,y+r,ink);
    }
    point(x,y,mix(0x4387a5,hue,k));
  }
  void canvas(Color hue){
    uint16_t tones[129];
    for(int i=0;i<=128;++i){
      float a=1-sqrtf(i/128.f);
      tones[i]=Panel::pack(mix(0x040a15,hue,a*sqrtf(std::max(0.f,a))));
    }
    for(int y=0;y<120;++y){
      int yy=(y-53)*(y-53)*22;
      auto row=p.pixels+y*160;
      for(int x=0;x<80;++x){
        int xx=159-2*x;
        row[x]=row[159-x]=tones[std::min(128,(yy+4*xx*xx)>>10)];
      }
    }
  }
  void heading(std::string_view word,Color hue,int y=102){
    text(p,word,80,y,hue,2);
    int end=75-width(word);
    for(int x=3;x<end;++x){
      auto ink=mix(0x132b46,hue,.64f*x/end);
      p.dot(x,y+6,ink);p.dot(159-x,y+6,ink);
    }
  }
  void badge(int x,int y,bool good){
    ball(x,y,17,0x08172b);ball(x,y,15,good?mint:gold);
    ball(x,y,13,good?0x08645a:0x9c3426);
    arc(x,y,12,193,300,good?0x29c8a9:0xfc7839);
    if(good){
      for(int j=0;j>=-1;--j){
        Color hue=j?cream:0x052b3f;
        line(x-8,y+j,x-3,y+5+j,hue,4+j);
        line(x-3,y+5+j,x+8,y-6+j,hue,4+j);
      }
    }else{
      frame(x-2,y-9,x+2,y+2,1,cream);ball(x,y+7,2,cream);
    }
    spark(x+11,y-11,0);
  }
  void plant(int x,int y){
    constexpr int dx[]={-9,-5,0,5,9,0},dy[]={-16,-21,-26,-23,-17,-17};
    for(int j=0;j<6;++j){
      int a=x+dx[j]+ir(sinf(t*tau/6+j)),b=y+dy[j];
      line(x,y-8,a,b,0x208555);ball(a,b,4,0x0c674f);ball(a-1,b-2,3,0x20b875);
      line(a-3,b-3,a-1,b-4,0xa2ef93);
    }
    for(int j=0;j<=9;++j){
      int w=8-j/4;
      rect(x-w,y-9+j,x+w,y-9+j,0xa34235);
      if(j&&j<9)rect(x-w+1,y-9+j,x+w-4,y-9+j,0xe6693d);
    }
    frame(x-10,y-12,x+10,y-8,1,0xff9944);line(x-8,y-12,x+2,y-12,0xffe595);
  }
  void air(bool good){
    canvas(good?0x164453:0x452036);
    Color rim=good?0x92e8d4:0xffbf72,edge=good?0x347689:0x953f38;
    frame(24,10,103,88,3,edge);frame(25,9,102,84,2,rim);rect(29,13,98,84,0x11324c);
    for(int y=15;y<83;++y)rect(31,y,96,y,mix(good?0x2359a4:0x623366,good?0x79efe1:0xff9a47,(y-15)/54.f));
    for(int r:{13,10,8})ball(76,32,r,mix(good?0x489ac8:0xd67559,0xffde64,r==13?.08f:r==10?.3f:1.f));
    ball(75,31,6,0xffed91);
    for(int x:{43,61,80}){
      int y=x==43?29:x==61?41:38;
      int a=x+ir(5*sinf(t*tau/6+y));
      Color hue=good?0xaff2ff:0xeb9b89;
      if(a<=92)ball(a,y,4,hue);
      if(a<=86)ball(a+5,y-2,5,hue);
      if(a<=82)ball(a+11,y,3,hue);
    }
    for(int x=31;x<=96;++x){
      int a=ir(std::min(48+abs(x-50)*.76f,51+abs(x-85)*.65f)),b=64+ir(4*sinf(x/9.f));
      rect(x,a,x,82,good?0x397fa2:0x934962);
      if(a<53)rect(x,a,x,53-abs(a-51)/2,good?0xc3edf2:0xffb583);
      rect(x,b,x,82,good?0x178087:0x58385e);
      rect(x,73+ir(3*sinf(x/10.f)),x,82,good?0x0b574d:0x302644);
    }
    for(int x:{37,44,51,63,76,84,90})for(int h:{0,5,10})for(int j=0;j<=11;++j){
      int w=j/2,y=52+x%10+h+j;
      rect(x-w,y,x+w,y,good?0x0a4747:0x2e2540);
    }
    for(int side:{-1,1}){
      int a=side==-1?25:102,w=17+ir(2*sinf(t*tau/6+side));
      for(int i=0;i<w;++i){
        int x=a+side*i,h=i*5/w;
        rect(x,12-h,x,82+h,i==w-1?rim:edge);
        if(i>2&&i<w-3){
          auto ink=mix(good?0x246795:0x72374d,0x15304a,float(i)/w);
          rect(x,16-h,x,45,ink);rect(x,49,x,78+h,ink);
          point(x,16-h,rim);point(x,49,rim);
          int y=18+(27-i)%16;
          rect(x,y,x,y+2,mix(edge,rim,.35f));
        }
        point(x,12-h,rim);
      }
      frame(a+side*w-1,43,a+side*w+1,51,1,gold);
    }
    rect(17,85,110,93,edge);rect(14,84,113,88,rim);line(15,84,112,84,ice);
    plant(23,94);
    for(int k=0;k<3;++k){
      int x=ir(89-113*fract(t/3+.31f*k));
      for(int i=0;i<30;++i)if(2<=x+i&&x+i<=93){
        int y=40+k*9+ir(2*sinf(i*.23f+k+t*tau/3));
        rect(x+i,y,x+i,y+(i<21),mix(0x3b829c,ice,(30-i)/30.f));
      }
    }
    badge(99,79,good);heading(good?"AIR OK":"AIR OUT",good?mint:gold);
  }
  void washer(bool done,bool dry){
    canvas(dry?0x5b2534:0x123e67);
    for(int x:{36,90})frame(x-5,91,x+5,97,2,0x345374);
    frame(26,9,102,94,5,0x3b5978);frame(24,6,100,91,5,0xcff2ff);
    frame(25,7,99,90,4,0x719bbf);frame(26,7,98,89,4,0x99c2db);
    line(28,7,95,7,cream);rect(27,27,97,88,0x81a9c5);
    frame(28,10,96,23,2,0x172d4b);frame(30,12,49,21,1,0x517593);
    line(34,18,45,18,0x162a4a,2);ball(62,16,6,0x467598);ball(62,16,5,ice);
    line(62,16,64,12,0x16639b,2);
    for(int k=0;k<4;++k)frame(75+5*k,14,77+5*k,18,1,done?mint:k==int(t*2)%4?aqua:0x275471);
    line(27,25,97,25,0x496b8d);line(27,26,97,26,0xd0eff5);
    ball(62,56,28,0x46688b);ball(62,56,27,0x14335a);ball(62,56,25,0x98c9e6);
    ball(62,56,23,0x4e81a7);ball(62,56,21,0x122747);
    arc(62,56,25,174,310,cream);arc(62,56,24,20,120,0x689bb8);
    frame(85,51,89,61,2,0xc7e7f2);
    float phase=t*tau/3;
    if(dry){
      ball(62,56,20,0xa64131);ball(62,56,18,0xd46a31);
      int x=62+ir(2*cosf(phase)),y=56+ir(2*sinf(phase));
      for(int j=-10;j<=11;++j){
        int w=j<-6?7+ir((j+10)*1.5f):j<=1?13-(j+6)/2:7;
        rect(x-w,y+j,x+w,y+j,cream);
        if(j>-10&&j<11)rect(x-w+1,y+j,x+w-1,y+j,0xffdd77);
      }
      arc(x,y-10,4,0,180,0xbd5826);line(x-5,y+8,x+6,y+8,0xf8a348,2);
      int k=0;
      for(int a:{9,17,108,116}){
        int b=60-ir(48*fract(t/3+k++*.21f));
        for(int i=0;i<22;++i){
          int u=a+ir(2*sinf(i*.32f+phase));
          rect(u,b+i,u+1,b+i,mix(0x42202b,gold,sinf(tau*i/44)));
        }
      }
    }else{
      for(int k=0;k<3;++k){
        float a=(done?.4f:-phase)+tau*k/3;
        int x=62+ir(16*cosf(a)),y=56+ir(16*sinf(a));
        ball(x,y,3,0x3078a2);ball(x-1,y-1,1,0x7ecce2);
      }
      for(int x=-20;x<=20;++x){
        int depth=ir(sqrtf(400-x*x));
        int level=ir(1.7f*sinf(x*.21f+phase*2)+(done?3+13*std::min(1.f,t/3):-1));
        for(int h=std::max(-depth,level);h<=depth;++h)
          point(62+x,56+h,h==level?ice:mix(0x1cd2eb,0x104293,(h-level)/16.f));
      }
      for(int k=0;k<8;++k){
        int x=(k%2?104:8)+k%4*4+ir(2*cosf(phase+k)),y=82-ir(66*fract(t/3+k*.17f)),r=2+k%4;
        ball(x,y,r,0x58c3ea);ball(x,y,r-1,0x153156);point(x-1,y-r+1,cream);
      }
    }
    arc(62,56,18,191,248,ice);arc(62,56,16,200,218,0x5cacca,1);
    line(28,86,96,86,0x4a7091);
    for(int x=33;x<50;x+=3)line(x,81,x,83,0x4e7391);
    if(done)badge(94,80,true);
    heading(dry?"DRY DONE":done?"WASH DONE":"WASHING",done?mint:aqua);
  }
  void bell(int x,int y,bool damped=false,bool quiet=false){
    float beat=fmodf(t,3),amp=quiet?0:.3f*(damped?std::max(0.f,1-(beat-1.1f)/1.7f):1);
    float angle=amp*sinf(t*tau/.75f),co=cosf(angle),si=sinf(angle);
    int tx=x+ir(22*si-amp*7*sinf(t*tau/.75f+.8f)),ty=y+ir(24*co);
    ball(tx,ty,4,quiet?0x165574:0x992d29);ball(tx,ty,3,quiet?ice:gold);
    constexpr Color palette[][5]={{0xa04a26,0xeb7b1d,0xffa529,0xffd350,0xfff39b},
      {0x31587b,0x488aa1,0x78bad4,0xa3eaf9,0xecfcff}};
    constexpr int widths[]={3,5,7,8,9,10,10,11,11,11,11,11,11,11,12,12,13,14,15,16,16,16,16};
    for(int j=-6;j<=28;++j)for(int i=-24;i<=24;++i){
      int u=ir(i*co-j*si),v=ir(i*si+j*co);
      if(v<0){
        int r=u*u+(v+2)*(v+2);
        if(5<=r&&r<=13)point(x+i,y+j,palette[quiet][3]);
        continue;
      }
      if(v>22||abs(u)>widths[v])continue;
      int w=widths[v],k=u==w||v==22?0:u>w*.48f?1:u>-w*.22f?2:3;
      if(u==1-w||v==1||v==19||((u==-8||u==-7)&&v>6&&v<13))k=4;
      if(v==16||v==17)k=1;
      point(x+i,y+j,palette[quiet][k]);
    }
    if(!quiet){
      for(float phase:{0.f,.25f}){
        float age=fmodf(beat-phase+.75f,.75f),a=amp*3*std::max(0.f,1-age/.75f);
        if(a>=.08f)for(int sign:{-1,1})for(int i=-9;i<=9;++i)
          p.tint(x+16+sign*(18+ir(age*8)-i*i/24),y+6+i,gold,a);
      }
    }else{
      for(int k=0;k<3;++k)text(p,"Z",x+36+k*7,y+4-5*k+ir(2*sinf(t*tau/6+k)),aqua);
    }
  }
  void door(bool opened){
    canvas(opened?0x3e2542:0x183959);
    for(int j=0;j<8;++j)for(int x=4+(j%2)*9;x<122;x+=19)
      if((x*7+j)%4==0)line(x,18+j*10,x+12,18+j*10,0x22405a);
    frame(21,10,79,89,2,0x345577);rect(19,9,77,88,0x699abb);
    rect(17,7,79,11,ice);rect(22,12,74,87,0x142947);
    rect(16,88,81,90,0xa2cde1);rect(14,91,83,93,0x54759b);rect(10,94,87,96,0x284667);
    line(4,97,122,97,0x345574);
    if(opened){
      for(int j=0;j<72;++j)rect(25,15+j,71,15+j,mix(0xffea8d,0xfc802b,j/72.f));
      for(int j=0;j<12;++j)rect(30-j,87+j,71+j,87+j,mix(0xffae49,0x582a37,j/12.f));
      int w=25+ir(6*sinf(t*tau/6));
      for(int i=0;i<w;++i){
        int x=25+i,tilt=ir(i*7.f/w);
        rect(x,15-tilt,x,85+tilt,i>=w-2?0x12335a:0x3c7ac1);
        if(i>3&&i<w-4)for(int j=0;j<2;++j){
          int a=j?55:21-tilt,b=j?78+tilt:45;
          rect(x,a,x,b,0x153460);rect(x,a+2,x,b-3,0x2561a1);point(x,b+1,0x6fbce8);
        }
      }
      ball(19+w,51,3,0x112744);ball(19+w,50,2,gold);
      for(int k=0;k<3;++k){
        float a=fract(t/2+k/3.f);
        int x=87+ir(a*25);
        auto ink=mix(0x142039,gold,sinf(tau*.5f*a));
        for(int i=-12;i<=12;++i){
          int u=x-abs(i)/2;
          rect(u,34+i,u+1,34+i,ink);
        }
      }
      badge(99,77,false);plant(17,95);
    }else{
      float q=fmodf(t,3),strength=std::max(0.f,1-std::min(q,fabsf(q-.75f))/.68f);
      rect(25,15,71,86,0x2266ab);line(25,15,71,15,0x6595da);
      for(int x:{29,49}){
        frame(x,19,x+17,43,1,0x0e2e59);
        for(int y:{21,32}){
          rect(x+2,y,x+15,y+9,mix(0xf09243,0xfff284,strength));
          line(x+2,y,x+14,y,0xffeeab);line(x+4,y+7,x+9,y+2,0xffd77d);
        }
        rect(x,62,x+17,81,0x14487c);rect(x+2,64,x+15,79,0x23588e);
        line(x,82,x+17,82,0x65a4e1);
      }
      frame(37,49,56,54,1,gold);rect(38,50,55,53,0x79342c);
      ball(65,56,4,0x103560);ball(65,55,3,gold);point(64,54,cream);
      plant(15,95);
      frame(88,58,108,84,3,0x8dc6df);frame(90,60,106,82,2,0x19395c);
      ball(98,69,6,coral);ball(98,69,4,mix(0xea492a,cream,strength));line(95,78,101,78,aqua);
      bell(97,19,true);spark(114,52,0);
    }
    heading(opened?"DOOR OPEN":"DOORBELL",gold);
  }
  void home(){
    canvas(0x393469);
    constexpr int stars[][2]={{15,22},{7,49},{39,16},{115,56},{103,25},{22,37}};
    for(auto& star:stars)spark(star[0],star[1],star[0]*tau/51,star[0]%2?gold:ice);
    for(int k=0;k<4;++k){
      float a=fract(t/3+k*.25f);
      int x=88+ir(a*13+2*sinf(t*tau/6+k)),y=25-ir(a*21);
      ball(x,y,2+ir(a*2),mix(0xb9def0,0x10162f,a));
    }
    rect(82,24,93,48,0xaf4340);frame(80,23,95,27,1,0xff8955);line(84,31,92,31,0xe36643);
    rect(13,91,115,95,0x125447);rect(28,51,99,91,0x245886);
    for(int y=56;y<91;y+=5)line(28,y,99,y,0x1c406b);
    for(int dx=-45;dx<=45;++dx){
      int x=64+dx,y=12+ir(abs(dx)*.8f);
      if(abs(dx)<=36)rect(x,y+8,x,51,0x2e71a9);
      rect(x,y,x,y+10,0x682948);rect(x,y+1,x,y+7,0xec5a35);point(x,y,0xffd176);
      if(dx%6==0)rect(x,y+5,x,y+7,0xba3435);
      if(dx%7==0)point(x,y+10,gold);
    }
    for(int x:{33,79}){
      float v=std::clamp((t-(x==33?.4f:1.05f))*2,0.f,1.f)*std::min(1.f,(6-t)*2);
      frame(x-2,59,x+17,81,1,0x102748);rect(x,61,x+15,79,mix(0x3b668a,0xffda64,v));
      line(x+7,61,x+7,80,0x8e4b3b,2);line(x,70,x+15,70,0x8e4b3b,2);line(x-3,82,x+18,82,ice,2);
    }
    rect(54,58,73,91,0x122a47);rect(56,60,71,91,0xc24b2c);
    rect(58,62,69,72,0xffcd56);ball(68,80,2,gold);
    line(52,91,75,91,0xd0e7e9,3);line(48,94,79,94,0x70a4cc,3);
    plant(20,94);plant(107,94);
    int y=37+ir(2*sinf(t*tau/3));
    for(int dy:{2,0}){
      Color hue=dy?0x692643:0xff4960;
      ball(59,y+dy,6,hue);ball(69,y+dy,6,hue);
      for(int j=0;j<14;++j){
        int w=11-ir(11*j/13.f);rect(64-w,y+dy+j,64+w,y+dy+j,hue);
      }
    }
    line(56,y-2,58,y-4,0xffebc1,2);
    text(p,"WELCOME",80,97,gold,2);text(p,"HOME",80,112,ice);
  }
  void next(int h,int m){
    canvas(0x1c3559);heading("NEXT ALARM",ice,6);
    for(int s:{-1,1}){
      line(64+s*10,66,64+s*16,75,gold,3);
      ball(64+s*16,37,8,gold);ball(64+s*16,38,6,0xe68124);
    }
    ball(64,53,22,0xdb8733);ball(64,52,21,0xfece65);ball(64,52,18,0x133b5e);
    for(int i=0;i<12;++i)point(64+ir(16*sinf(i*tau/12)),52-ir(16*cosf(i*tau/12)),ice);
    auto hand=[&](float a,int r,Color color,int w){line(64,52,64+ir(r*sinf(a*tau)),52-ir(r*cosf(a*tau)),color,w);};
    char buf[12];
    if(h>=0){
      hand(h/12.f+m/720.f,10,gold,3);hand(m/60.f,14,ice,2);
      snprintf(buf,sizeof(buf),"%02u:%02u",unsigned(h)%24,unsigned(m)%60);
    }else{
      snprintf(buf,sizeof(buf),"--:--");
    }
    hand(t/6,13,coral,1);ball(64,52,2,cream);
    text(p,buf,80,85,gold,4);
  }
  void alarm(int h,int m,bool quiet){
    // Rebuild the clock over a dark skyline without using a fake date or weather.
    for(int y=0;y<120;++y){
      Color hue=mix(0x030916,quiet?0x293f78:0x87374e,std::max(0.f,(y-33)/69.f));
      p.box(0,y,160,1,hue);
    }
    for(int k=0;k<31;++k){
      int x=(k*43+11)%160,y=(k*51+4)%83;
      p.dot(x,y,mix(0x173047,ice,.38f+.25f*sinf(t*tau/3+k)));
    }
    for(int k=0;k<18;++k){
      int x=9*k,y=81+(k*29+11)%22;
      p.box(x,y,10,120-y,0x163154);
      p.box(x+1,y+1,8,119-y,0x0b1c31);
      if(k%3==1)p.box(x+3,y-5,1,6,0x2d5079);
      for(int j=y+3;j<116;j+=4)for(int a:{2,5})
        p.box(x+a,j,2,2,(j*7+k*31+a)%11?0x214569:0xffbb54);
    }
    constexpr uint8_t masks[]={63,6,91,79,102,109,125,7,127,111};
    constexpr int center[]={31,60,99,128},dx[]={0,9,9,0,-9,-9,0},ys[]={17,29,53,65,53,29,41};
    constexpr Color pal[][7]={{0x4b86aa,0x74c0da,0xddfcff,0xe3fdff,0xb6ecff,0x60a4cb,0x2d5779},
                              {0xb66618,0xffb326,0xffe27c,0xffe792,0xffc02e,0xee860d,0x9b4711}};
    const int digits[]={h/10,h%10,m/10,m%10};
    for(int d=0;d<4;++d){
      int mask=h<0?64:masks[digits[d]];
      for(int i=0;i<7;++i)if(mask&(1<<i)){
        int x=center[d]+dx[i],y=ys[i];
        for(int j=-3;j<=3;++j){
          int span=(dx[i]?11:8)-abs(j);
          Color hue=pal[d/2][j+3];
          if(dx[i])p.box(x+j,y-span,1,2*span+1,hue);
          else p.box(x-span,y+j,2*span+1,1,hue);
        }
      }
    }
    for(int y:{27,51}){
      Color hue=mix(0x2e5c80,aqua,.65f+.35f*cosf(t*tau));
      p.box(79,y,2,6,hue);p.box(78,y+1,4,4,hue);
    }
    bell(quiet?61:64,79,false,quiet);
    frame(38,108,90,120,2,dim);frame(39,109,89,119,1,0x0b1930);
    text(p,quiet?"SNOOZED":"ALARM",80,109,quiet?ice:gold);
  }
  void tapTest(uint32_t age){
    canvas(0x10243f);
    uint32_t last=(taps.count+59)%60;
    bool recent=taps.count&&age-taps.when[last]<1450;
    heading(!recent?"TAP TEST":taps.paired[last]?"DOUBLE":"SINGLE",recent?mint:ice,5);
    // Each accepted release is a single impulse. No fabricated pressure or IMU readings.
    for(int x=5;x<155;++x){
      if(x%5==0)for(int y=28;y<79;y+=10)p.dot(x,y,dim);
      p.dot(x,79,x%10==5?slate:dim);
    }
    for(uint32_t i=0;i<std::min<uint32_t>(60,taps.count);++i){
      uint32_t dt=age-taps.when[i];
      if(dt>=3200)continue;
      int x=153-int(dt*148/3200),y=taps.paired[i]?26:43;
      Color hue=taps.paired[i]?mint:aqua;
      p.box(x-1,y,3,79-y,mix(0x0a162b,hue,.45f));
      p.box(x,y,1,79-y,hue);p.box(x-1,y,3,2,hue);
    }
    p.box(80,85,1,32,dim);
    for(int i=0;i<2;++i){
      char buf[16];
      snprintf(buf,sizeof(buf),"%u",unsigned(i?taps.pairs:taps.count));
      text(p,i?"DOUBLES":"TAPS",40+80*i,87,i?mint:aqua);
      text(p,buf,40+80*i,100,i?mint:aqua,2,72);
    }
  }
};
} // namespace notice_detail

inline void resetNoticeTaps(){notice_detail::taps.count=notice_detail::taps.pairs=0;}
inline void noticeTap(uint32_t ageMs,bool isDouble){
  auto& log=notice_detail::taps;
  auto i=log.count++%60;
  log.when[i]=ageMs;log.paired[i]=isDouble;
  if(isDouble)++log.pairs;
}

inline void noticeCard(Panel &p,int index,uint32_t ageMs,int hh,int mm){
  notice_detail::Art art{p,float(ageMs%6000)*.001f};
  if(hh<0||hh>23||mm<0||mm>59){hh=-1;mm=-1;}
  switch(index){
    case 0:case 1:art.air(index==1);break;
    case 2:case 3:case 4:art.washer(index!=2,index==4);break;
    case 5:case 6:art.door(index==5);break;
    case 7:art.home();break;
    case 8:art.next(hh,mm);break;
    case 9:case 10:art.alarm(hh,mm,index==10);break;
    case 11:art.tapTest(ageMs);break;
    default:break;
  }
}
} // namespace pixel
