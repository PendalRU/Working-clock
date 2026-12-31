#pragma once
#include "Crew64.hpp"

namespace crew {
namespace winter {

// The little stage uses the street between the digits and the curb.
// Local x increases in the builder's direction of travel.
struct Stage {
  Canvas& c;
  int dir,center;
  static constexpr Ink snow=0xebfaff,ice=0x9bd5ed,shadow=0x5788bd;
  static constexpr Ink coal=0x162339,carrot=0xff7224,wool=0xf9384b;
  int screenX(int x) const {return center+dir*x;}
  void pixel(int x,int y,Ink ink) const {
    if(y>=cityTop && y<=floorY)c.dot(screenX(x),y,ink);
  }
  void row(int x,int y,int length,Ink ink) const {
    for(int i=0;i<length;++i)pixel(x+i,y,ink);
  }
  void ball(int x,int y,int radius) const {
    for(int j=-radius;j<=radius;++j){
      int r=radius-(abs(j)==radius);
      for(int i=-r;i<=r;++i){
        Ink tone=j==radius || (i==r && j>0)?shadow:
          (i+j>=radius || j==radius-1)?ice:snow;
        pixel(x+i,y+j,tone);
      }
    }
  }
  void hat(int x,int y) const {
    row(x-2,y-2,5,0x293d66);
    row(x-2,y-1,5,0x1bacd3);
    row(x-3,y,7,0x3f568a);
    row(x-2,y-2,2,snow);
    pixel(x+2,y-1,0xffcb45);
  }
  void friendAt(int t,int x) const {
    int sink=mix(0,15,ease(progress(t,40900,43000)));
    int radius=t<1200?2:3;
    int y=floorY-radius+sink;
    if(sink){
      int half=t<42300?5:mix(5,-1,progress(t,42300,43500));
      row(-half,floorY,2*half+1,0x5ca7dc);
    }
    ball(x,y,radius);
    if(t<2800){
      // A blue fleck follows the turn of the rolling snowball.
      constexpr int dx[]={0,1,1,1,0,-1,-1,-1},dy[]={-1,-1,0,1,1,1,0,-1};
      int a=((x+38)/2)%8;
      pixel(x+dx[a],y+dy[a],0x719fcd);
      pixel(x-3,floorY-1-(t/110)%2,ice);
    }
    if(t<3500)return;
    // The second ball starts on the pavement, then rises in the worker's
    // hands before being set on top of the base.
    int hx=mix(-6,0,ease(progress(t,4330,5090)));
    int hy=mix(floorY-2,floorY-9,ease(progress(t,3830,4570)))+sink;
    if(t<3760){
      ball(hx,floorY-1,1);
      return;
    }
    ball(hx,hy,2);
    if(t<5200)return;
    bool blink=(t+310)%5300<105;
    pixel(-1,hy-1,blink?shadow:coal);
    pixel(1,hy-1,blink?shadow:coal);
    if(t>=5450){
      row(-1,hy+1,2,coal);
      pixel(1,hy,coal);
      pixel(0,y-1,coal);
      pixel(0,y+1,coal);
    }
    if(t>=5700){
      // The first attempt droops. One last push straightens the carrot.
      int tilt=t>=5940 && t<6360;
      pixel(0,hy,carrot);
      pixel(-1,hy,0xff9a27);
      pixel(-2,hy+tilt,0xff9324);
      pixel(-3,hy+tilt,carrot);
    }
    if(t>=6580){
      int width=mix(1,6,progress(t,6580,6950));
      row(-2,hy+3,width,wool);
      if(t>=6950){
        pixel(2,hy+4,0xffb748);
        pixel(2,hy+5,0xe52349);
        pixel(3,hy+5+(t/600)%2,wool);
      }
    }
    if(t>=7250){
      int hatX=mix(-4,0,ease(progress(t,7250,7870)));
      int lift=t<7500?mix(4,0,progress(t,7250,7500)):0;
      hat(hatX,hy-2+lift);
    }
    if(t>=7970 && sink<3){
      // The far twig gives a small wave as the builder walks away.
      int wave=(t>=8620 && t<10300 && (t/275)%2)?1:0;
      for(int s:{-1,1}){
        if(s<0 && t<8850)continue;
        int up=s>0?wave:0;
        pixel(s*4,y-1,0xca854a);
        pixel(s*5,y-2,0xf6ad68);
        pixel(s*6,y-2-up,0xe9a15c);
        pixel(s*5,y-3,0xe9a15c);
      }
    }
  }
  void builder(int t,int x,bool lively) const {
    if(t>=10500)return;
    int pos=x-7;
    bool leaving=t>=8410;
    int face=leaving?-dir:dir;
    int step=(t/140)%2?1:-1;
    int reachY=floorY-3;
    if(t>=2800 && t<3500)pos=mix(-7,-11,progress(t,2800,3500));
    if(t>=3500 && t<5090){
      pos=mix(-11,-7,ease(progress(t,4330,5090)));
      reachY=mix(floorY-2,floorY-9,ease(progress(t,3830,4570)));
    }
    if(t>=5090 && t<6580)reachY=floorY-9+(t>=5940 && t<6360);
    if(t>=6580 && t<7250)reachY=floorY-6;
    if(t>=7250 && t<7950)reachY=mix(floorY-7,floorY-11,progress(t,7250,7500));
    if(leaving)pos=mix(-7,-39,progress(t,8410,10500));
    bool touch=t<2800 || (t>=3500 && t<7950);
    if(!touch && !leaving)step=0;
    if(t>=3500 && touch)step=-dir;
    c.worker(screenX(pos),floorY,face,step,false,false,Gesture::Still,false,Persona::Builder,
             {},lively && (t<2800 || leaving),touch?dir:0);
    if(touch){
      c.reach(screenX(pos),floorY,dir,reachY);
      if(t>=3500 && t<7950)pixel(pos+4,reachY,0xffefd7);
    }
  }
};
} // namespace winter

// Derive everything from local time. No persistent snowman can block a
// minute transition after a jump in time or an interrupted weather preview.
inline void drawSnowman(Canvas& c,const View& v,uint32_t townMs){
  if(v.phase>=0 || v.live.second<5 || v.live.second>48)return;
  int t=(v.live.second-5)*1000+int(townMs%1000u);
  if(t>=43500)return;
  bool left=(v.live.minute%2)==0;
  winter::Stage stage{c,left?1:-1,left?31:32};
  int x=mix(-36,0,progress(t,0,2800));
  stage.friendAt(t,x);
  stage.builder(t,x,v.lively);
}
} // namespace crew
