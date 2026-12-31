// Shared artwork for the 160x120 and 128x128 clocks.
#pragma once
#include "Panorama.hpp"
#include <cstdlib>
namespace pixel::giants::drawing {
constexpr uint32_t graphite=0x4c424d;
constexpr uint32_t shadow=0x261b29;
constexpr uint32_t contour=0x1e0e1e;
constexpr uint32_t shell=0x60526d;
constexpr uint32_t spine=0xf17cac;
constexpr uint32_t rose=0xd85c8e;
constexpr uint32_t fur=0x3f3333;
constexpr uint32_t furLight=0x5b474e;
constexpr uint32_t chest=0x807473;
constexpr uint32_t cheek=0xa98782;
constexpr uint32_t metal=0xf0a72a;
constexpr uint32_t sleeve=0xb17b27;
constexpr uint32_t glint=0xffde65;
}
namespace pixel::giants {
// Native screen coordinates. A small optional sprite sheet captures a single
// pose for the airborne spin without allocating another display framebuffer.
struct Ink {
  Panel &p;
  // RGB565 palette per pose. Index zero is transparent. The same 8.4 KiB
  // store is reused for every limb and body without allocating on the heap.
  static constexpr int sw=96,sh=84;
  struct Sheet {
    uint8_t cells[sw*sh];
    uint16_t colors[256];
    void clear(){
      std::fill_n(cells,sw*sh,0);
      std::fill_n(colors,256,0);
    }
    uint16_t get(int at)const{return colors[cells[at]];}
    void set(int at,uint16_t color){
      uint8_t k=uint8_t(color^(color>>8));
      for(int i=0;i<256;++i,++k){
        if(!k)continue;
        if(!colors[k]||colors[k]==color){
          colors[k]=color;cells[at]=k;return;
        }
      }
    }
  };
  Sheet *sheet=nullptr;
  uint32_t *sky=nullptr;
  void dot(int x,int y,uint32_t c){
    if(sky&&y<0&&y>=-8&&unsigned(x-16)<128){sky[(y+8)*128+x-16]=c;return;}
    if(!sheet){p.dot(x,y,c);return;}
    if(unsigned(x)<sw&&unsigned(y)<sh)
      sheet->set(y*sw+x,uint16_t((c>>8&0xf800)|(c>>5&0x07e0)|(c>>3&31)));
  }
  void tint(int x,int y,uint32_t c,float a){
    if(sky&&y<0&&y>=-8&&unsigned(x-16)<128){
      auto &d=sky[(y+8)*128+x-16];d=Panel::blend(d,c,a);return;
    }
    if(!sheet){p.tint(x,y,c,a);return;}
    if(unsigned(x)<sw&&unsigned(y)<sh)
      dot(x,y,Panel::blend(Panel::expand(sheet->get(y*sw+x)),c,a));
  }

  void box(int x,int y,int w,int h,uint32_t c){
    if(!sheet&&(!sky||y>=0)){p.box(x,y,w,h,c);return;}
    for(int v=0;v<h;v++)for(int u=0;u<w;u++)dot(x+u,y+v,c);
  }
  void oval(int x,int y,int rx,int ry,uint32_t c){
    if(rx<0||ry<0)return;
    if(!ry){box(x-rx,y,2*rx+1,1,c);return;}
    for(int v=-ry;v<=ry;v++){
      const int span=int(lroundf(rx*sqrtf(float(ry*ry-v*v))/ry));
      box(x-span,y+v,2*span+1,1,c);
    }
  }
  void disk(int x,int y,int r,uint32_t c){oval(x,y,r,r,c);}
  void line(int x,int y,int a,int b,uint32_t c,int width=1){
    const int dx=abs(a-x),dy=-abs(b-y),sx=x<a?1:-1,sy=y<b?1:-1;
    int err=dx+dy;
    for(;;){
      if(width==1)dot(x,y,c);
      else if(width<4)box(x-width/2,y-width/2,width,width,c);
      else if(width&1)disk(x,y,width/2,c);
      else{
        const int half=width/2;
        box(x-half+1,y-half,width-2,width,c);
        box(x-half,y-half+1,width,width-2,c);
      }
      if(x==a&&y==b)break;
      const int e=err*2;
      if(e>=dy){err+=dy;x+=sx;}
      if(e<=dx){err+=dx;y+=sy;}
    }
  }
};
} // namespace pixel::giants
namespace pixel::giants {
namespace orchard {
// A silverback in three-quarter view. The arm is drawn separately so that
// the articulated gauntlet follows the contact point throughout the swing.
constexpr uint32_t ink=0x17121e,night=0x281e2a,coat=drawing::fur,fur=drawing::furLight,
  edge=0x957582,skin=drawing::chest,light=drawing::cheek,pale=0xe6b894,
  bronze=0x733820,copper=drawing::sleeve,gold=drawing::metal,lit=drawing::glint,glint=0xfff6b6;
inline int rnd(float v){return int(lroundf(v));}

inline void hand(Ink& g,int x,int y,bool wave,int dir){
  if(wave){
    for(int i=0;i<4;i++){
      const int tip=x+4*i-6,v=y-11+(i==0?3:i==3?1:0);
      g.box(tip-2,v-1,5,y-v,ink);
      g.box(tip-1,v,3,y-v,gold);g.box(tip-1,v,2,2,glint);
      g.box(tip-1,v+3,3,1,bronze);
    }
    g.line(x+3*dir,y+1,x+9*dir,y-5,ink,6);
    g.line(x+3*dir,y+1,x+9*dir,y-5,gold,4);
    g.oval(x,y,8,7,ink);g.oval(x,y,7,6,copper);
    g.oval(x,y-1,7,5,gold);g.box(x-5,y-5,10,2,lit);
    g.oval(x,y,4,4,bronze);g.oval(x,y,3,3,night);
    g.box(x-1,y-2,3,4,lit);g.box(x-2,y-1,5,2,glint);
    return;
  }
  g.oval(x,y,9,8,ink);g.oval(x,y,8,7,bronze);
  g.box(x-6,y-6,13,9,copper);g.box(x-6,y-6,11,7,gold);
  g.box(x-5,y-6,10,1,lit);g.box(x-5,y-5,3,1,glint);
  for(int n=0;n<4;n++){
    const int u=x-6+n*4,v=y+(n==0||n==3?-1:0);
    g.box(u-2,v-1,5,7,ink);g.box(u-1,v,3,6,copper);
    g.box(u-1,v,3,4,gold);g.box(u-1,v,3,1,lit);g.dot(u-1,v,glint);
  }
  g.oval(x+dir*6,y-2,3,4,ink);g.oval(x+dir*6,y-2,2,3,copper);
  g.box(x+dir*6-1,y-5,3,4,gold);g.box(x+dir*6-1,y-5,2,1,glint);
}

inline void leg(Ink& g,int x,int y,int floor,int side,int dir,float bend,float walk){
  float stride=0,lift=0;
  if(walk>=0){
    const float q=fmodf(walk*.15915494f+(side<0?.5f:0.f),1.f);
    if(q<.5f)stride=6.f-24.f*q;
    else{lift=sinf((2*q-1)*3.14159265f);stride=-6.f*cosf((2*q-1)*3.14159265f);}
  }
  const int a=x+side*6,b=a+dir*rnd(stride),v=floor-rnd(lift*4);
  const int k=(a+b)/2+side*rnd(2+4*bend)+dir*rnd(3*lift),h=(v+y)/2-2;
  g.line(a,y,k,h,ink,13);g.line(k,h,b,v-4,ink,11);
  g.line(a,y,k,h,coat,11);g.line(k,h,b,v-4,coat,9);
  g.line(a+2,y,k+2,h,fur,4);
  g.oval(b+dir,v-2,7,3,ink);g.oval(b+dir,v-2,6,2,fur);
  for(int i=0;i<3;i++)g.box(b+dir*(i*2+1),v-2,1,2,skin);
}

inline void arm(Ink& g,int sx,int sy,int x,int y,int side,bool open){
  const int dx=x-sx,dy=y-sy;
  const float distance=sqrtf(float(dx*dx+dy*dy));
  const float bend=std::clamp((30.f-distance)/17.f,0.f,1.f);
  const int ex=sx+rnd(dx*.48f+side*9*bend),ey=sy+rnd(dy*.48f+5*bend);
  g.line(sx,sy,ex,ey,ink,16);g.line(ex,ey,x,y,ink,13);
  g.line(sx,sy,ex,ey,coat,14);g.line(ex,ey,x,y,coat,11);
  g.oval(sx,sy-2,7,6,fur);g.oval(sx,sy-3,6,4,edge);
  g.oval(sx,sy-1,7,5,fur);
  g.line(sx+5*side,sy-2,sx+8*side,sy+1,fur,2);
  g.line(sx+3*side,sy+1,sx+4*side,sy+4,coat,2);
  g.line(sx-side,sy+2,ex,ey,night,3);
  if(side>0){
    g.oval(x,y,6,6,ink);g.oval(x,y-1,5,5,fur);
    for(int i=-1;i<=1;i++){g.box(x+i*3-1,y,2,4,skin);g.dot(x+i*3-1,y,light);}
    return;
  }
  const float u=std::min(.89f,10.f/std::max(1.f,sqrtf(float((x-ex)*(x-ex)+(y-ey)*(y-ey)))));
  const int wx=x+rnd((ex-x)*u),wy=y+rnd((ey-y)*u);
  g.line(wx,wy,x,y,ink,15);g.line(wx,wy,x,y,copper,13);
  g.line(wx-1,wy-1,x-1,y-1,gold,10);
  g.disk(wx,wy,6,ink);g.disk(wx,wy,5,gold);g.disk(wx,wy,4,bronze);
  g.disk(wx,wy,3,night);g.disk(wx,wy,2,lit);g.dot(wx-1,wy-1,glint);
  hand(g,x,y,open,1);
}

inline void head(Ink &g,int x,int y,int dir,int ms,bool happy){
  // Crown, swept fur, cheek tufts and a broad projecting lower jaw.
  g.oval(x,y+10,11,10,ink);g.oval(x,y+9,10,9,coat);
  g.oval(x,y+7,9,7,fur);g.oval(x,y+9,9,7,coat);
  for(int i=-1;i<=1;i++){
    g.line(x+i*4,y+3,x+i*4-dir*2,y+abs(i),fur,3);
    g.dot(x+i*4-dir*2,y-1+abs(i),edge);
  }
  g.oval(x-8*dir,y+10,3,4,ink);g.oval(x-8*dir,y+10,2,3,skin);
  g.oval(x-8*dir,y+11,1,2,coat);
  g.line(x-6*dir,y+9,x-8*dir,y+15,fur,3);
  g.line(x-5*dir,y+11,x-6*dir,y+16,night,2);
  int cx=x+3*dir;
  g.oval(cx,y+9,7,6,ink);g.oval(cx,y+9,6,5,skin);
  for(int s:{-1,1}){
    int a=cx+s*3;
    g.line(a-s*2,y+8,a+s*2,y+6,ink,2);
    g.line(a-s,y+6,a+s*2,y+5,light);
    g.box(a-2,y+8,5,2,ink);
    if(!happy && ms%3450>95){
      g.box(a-1,y+8,2,1,lit);g.dot(a,y+8,glint);
    }else if(happy)g.line(a-1,y+7,a+1,y+7,ink);
  }
  cx+=dir;
  g.oval(cx,y+14,8,6,ink);g.oval(cx,y+14,7,5,skin);
  g.oval(cx,y+13,7,3,light);g.oval(cx,y+11,4,2,ink);
  g.box(cx-2,y+10,5,1,fur);
  g.line(cx-4,y+15,cx+4,y+15,ink);
  if(happy){
    g.line(cx-5,y+13,cx-3,y+15,ink);g.line(cx+5,y+13,cx+3,y+15,ink);
    g.box(cx-3,y+14,7,1,0xffffd6);
  }else{
    g.dot(cx-5,y+16,ink);g.dot(cx+5,y+16,ink);
  }
  g.box(cx-2,y+17,4,1,light);
}
} // namespace orchard

inline void monkey(Ink& g,int x,int floor,float squat,int handX,int handY,
                   bool open,bool facingRight,float walk,int ms,bool happy){
  using namespace orchard;
  const int dir=facingRight?1:-1;
  const float bend=std::clamp(squat,0.f,1.f);
  const int bob=walk<0?0:rnd(2.f*fabsf(sinf(walk)));
  const int y=floor-53+rnd(10*bend)-bob;
  const int neck=x+dir*rnd(2+2*bend);
  leg(g,x,y+34,floor,1,dir,bend,walk);
  leg(g,x,y+34,floor,-1,dir,bend,walk);
  arm(g,x+13,y+20,x+20-(walk>=0?rnd(7.f*cosf(walk)):0),y+36-rnd(4*bend),1,false);
  g.oval(x,y+25,17,17,ink);g.oval(x,y+25,16,16,coat);
  g.oval(x,y+19,18,11,fur);g.oval(x,y+22,17,11,coat);
  const int cx=x+dir*3;
  g.oval(cx,y+28,9,10,night);g.oval(cx,y+28,8,9,fur);
  for(int i:{-1,1}){
    const int n=cx+i*6;
    g.oval(n,y+24,7,6,night);g.oval(n,y+23,7,5,skin);
    g.line(n-3,y+21,n+2,y+20,light,2);
    g.line(n-i*3,y+30,n+i,y+30,coat);
    g.line(n-i*3,y+33,n,y+33,coat);
  }
  for(int i=0;i<2;i++)g.line(cx+5+3*i,y+20,cx+2+3*i,y+25,pale);
  arm(g,x-13,y+20,handX,handY,-1,open);
  head(g,neck,y,dir,ms,happy);
  if(handX>x-18 && handY<y+23)hand(g,handX,handY,open,1);
}
} // namespace pixel::giants
namespace pixel::giants {
namespace slate {
// Graphite, mauve and reflected light from the dorsal plates.
constexpr uint32_t ink=drawing::contour,dark=drawing::shadow,mid=drawing::graphite,lit=drawing::shell,
                   edge=0x947795,rim=drawing::rose,tooth=0xdac6c1;
inline int roundpx(float f){return int(lroundf(f));}

// A pivot at the ear keeps the jaw pointing down the beam as it opens.
inline void skull(Ink &g,int x,int y,float aim,float flat,float energy,int ms){
  static constexpr char head[][23]={
    "      #######         ",
    "    ##hhhhhhl##       ",
    "  ##hllmmlllmll##     ",
    " #hllmm#mlmmhlml#     ",
    "#hllmdmmllhl#####h##  ",
    "#lmm#dmll##rrddhhlhl# ",
    "#lmmdmml#deww#mlmm#lh#",
    "#md#dllmmd###dlhmmmml#",
    "#mdmmhl#mmmdmmdlml#mm#",
    "#mddll#mdddmmdd###### ",
    " #mmdll###dd###t t t  ",
    " #dmmdmmd###          ",
    "  #ddmmld#            ",
    "   #ddmd#             "};
  static constexpr char jaw[][16]={
    "        t t t  ",
    "  ###pppppppp# ",
    " #mlll#####ml# ",
    "  #dmmlmmlml#  ",
    "    #ddddd##   ",
    "     #####     "};
  const float a=1.09f*aim,cs=cosf(a),sn=sinf(a),s=1-.28f*flat;
  auto sample=[&](char c)->uint32_t{
    switch(c){
      case '#':return ink;case 'd':return dark;case 'm':return mid;
      case 'l':return lit;case 'h':return Panel::blend(edge,0xffbbdcu,energy*.6f);
      case 'e':return 0xff4b82u;case 'w':return ms%3650<100?mid:0xffe6a3u;
      case 'r':return 0xae5573u;case 't':return tooth;
      case 'p':return Panel::blend(0x802247,0xffbef2,energy);
      default:return 0u;
    }
  };
  for(int j=-18;j<=12;j++)for(int i=-14;i<=21;i++){
    const int u=roundpx(cs*i-sn*j/s),v=roundpx(sn*i+cs*j/s);
    const int row=v+7,col=u+7;
    uint32_t c=0;
    if(v>=3 && v<=6+aim*4 && u>=1 && u<=11)
      c=Panel::blend(0x5c1235,0xff8ad0,energy);
    int h=v-3-roundpx(aim*.40f*(u-1));
    if(unsigned(h)<6&&unsigned(u)<15&&jaw[h][u]!=' ')c=sample(jaw[h][u]);
    if(unsigned(row)<14&&unsigned(col)<22&&head[row][col]!=' ')c=sample(head[row][col]);
    if(c)g.dot(x+i,y+j,c);
  }
  if(flat>.54f){
    g.line(x+3,y-3,x+7,y+1,tooth);
    g.line(x+3,y+1,x+7,y-3,tooth);
  }
}
} // namespace slate
inline void rex(Ink &g,int x,int floor,float walk,float aim,float flat,float charge,int ms){
  using namespace slate;
  const float up=1-flat;
  aim*=up;
  const bool moving=walk>=0;
  const float bob=moving?fabsf(sinf(walk))*1.6f*up:0;
  auto Y=[&](int h){return floor-roundpx(h*(1-.56f*flat)+bob*std::min(h/18.f,1.f));};
  auto stroke=[&](int a,int b,int c,int d,uint32_t color,int w=1){
    g.line(x+a,Y(b),x+c,Y(d),color,w);
  };
  auto oval=[&](int a,int b,int w,int h,uint32_t color){
    g.oval(x+a,Y(b),w,roundpx(h*(1-.55f*flat)),color);
  };
  auto fin=[&](int a,int b,int w,int h,int offset=0){
    // Broken blade with a dark rim, a second point and a hot pink spine.
    float pulse=std::clamp(charge*2.7f-.024f*b,0.f,1.f);
    auto pink=Panel::blend(drawing::spine,0xffb5e3,pulse);
    auto shine=Panel::blend(0xffbed9,0xfff9ff,pulse);
    auto edgeColor=Panel::blend(0x8c265e,0xff53cc,pulse);
    int y=Y(b)-offset,rx=x+a;
    int dy=std::max(3,Y(b)-Y(b+h));
    for(int i=0;i<=w;i++){
      const float f=float(i)/w;
      int top=y-roundpx(dy*(.65f+.35f*f));
      int bottom=y-roundpx(dy*(f*f*f-.14f));
      if(i>w*2/5&&i<w*3/4)top+=std::max(1,dy/6);
      if(i==w)bottom=top;
      int u=rx-i;
      g.line(u,top-1,u,std::max(top,bottom),edgeColor);
      if(bottom>top)g.line(u,top,u,bottom-1,pink);
      g.dot(u,top,shine);
      if(bottom-top>4)g.dot(u,bottom-2,edgeColor);
    }
  };
  // Fins and banded tail curl back towards the street.
  const float sway=3*sinf(ms*.0055f)*up;
  for(int i:{32,27,22,17,12}){
    float q=(39-i)/34.f;
    int back=roundpx(5+13*q*q)+roundpx(1+9*q)-1;
    fin(-i,back,(35-i)/3+2,5+(32-i)/5,-roundpx(sway*(1-q)));
  }
  for(int i=39;i>=5;i--){
    float q=(39-i)/34.f;
    int y=Y(roundpx(5+13*q*q))+roundpx(sway*(1-q));
    int r=roundpx((1+9*q)*(1-.41f*flat));
    g.line(x-i,y-r,x-i,y+r,ink);
    g.line(x-i,y-r+1,x-i,y+r-1,dark);
    if(r>=2)g.line(x-i,y-r+1,x-i,y+r/3,i%5?mid:dark);
    g.dot(x-i,y-r+1,i%4?lit:rim);
  }
  fin(-9,17,11,11);fin(-9,23,15,12);fin(-8,30,16,13);
  fin(-6,36,16,13);fin(-3,42,15,11);fin(1,48,12,10);fin(4,51,8,7);
  auto leg=[&](bool far){
    float phase=walk+(far?3.14159265f:0);
    int anchor=far?5:-6;
    int foot=anchor+(moving?roundpx(-5*cosf(phase)*up):0)+(far?1:-1)*roundpx(5*flat);
    int lift=moving?roundpx(6*std::max(0.f,sinf(phase))*up):0;
    int knee=(foot+anchor)/2+3;
    int fy=Y(lift),ky=Y(11+lift/2);
    auto skin=far?dark:mid;
    for(int n=0;n<2;n++){
      auto c=n?skin:ink;
      g.line(x+anchor,Y(20),x+knee,ky,c,13-2*n);
      g.line(x+knee,ky,x+foot,fy-5,c,10-2*n);
      g.oval(x+foot+2,fy-3,7-n,3-n,c);
    }
    if(!far){
      oval(anchor,20,7,8,mid);oval(anchor-2,22,5,4,lit);
      stroke(anchor-5,24,anchor-3,26,edge);
      stroke(anchor-5,21,anchor,19,mid);
      g.line(x+foot-3,fy-5,x+knee-4,ky,lit,2);
      g.line(x+knee,ky-2,x+knee+3,ky-3,dark);
    }
    for(int k=0;k<3;k++){
      int tx=x+foot+3*k;
      g.line(tx,fy-3,tx+2,fy-1,ink,2);
      g.line(tx,fy-3,tx+1,fy-2,far?lit:edge);
    }
  };
  leg(true);
  stroke(11,37,17,29,ink,8);
  stroke(17,29,20,25,dark,5);
  for(int j=0;j<3;j++)stroke(18+j*2,25,17+j*2,22+j,ink);
  // Broad hips taper to a thick arched neck.
  for(int i=0;i<2;i++){
    oval(-1,26,14-i,17-i,i?mid:ink);
    oval(0,37,12-i,12-i,i?mid:ink);
    stroke(-1,40,6,52,i?mid:ink,17-i*2);
  }
  oval(-6,31,6,10,lit);oval(-3,41,5,7,lit);
  oval(5,30,7,13,dark);oval(8,33,4,8,mid);
  stroke(-8,42,-5,47,edge,2);stroke(-12,33,-11,37,rim);
  stroke(-7,45,0,50,mid,2);stroke(-6,44,-2,47,mid);
  stroke(-9,37,-6,39,mid);stroke(-11,34,-8,36,mid);
  stroke(-12,29,-9,30,dark);stroke(-12,26,-9,27,dark);
  stroke(9,31,11,32,lit);stroke(9,28,12,29,lit);
  leg(false);
  skull(g,x+7,Y(53)+roundpx(flat),aim,flat,charge,ms);
  // Near shoulder, elbow, wrist and three curled fingers.
  int elbow=2+(moving?roundpx(2*sinf(walk)):0);
  int hand=elbow+7-roundpx(3*aim);
  for(int i=0;i<2;i++){
    stroke(2,40,elbow,33,i?mid:ink,11-2*i);
    stroke(elbow,33,hand,27,i?mid:ink,9-2*i);
  }
  oval(0,41,4,4,lit);
  stroke(-3,42,-1,44,edge);stroke(-1,41,2,43,mid);
  stroke(elbow-3,33,hand-2,28,lit,2);
  stroke(elbow+1,35,elbow+3,36,dark);
  for(int i=0;i<3;i++){
    int u=hand-2+2*i;
    stroke(u,27,u+2,25-i,ink,2);
    stroke(u,27,u+1,26-i,lit);
    stroke(u+2,25-i,u+1,23-i,edge);
  }
}
} // namespace pixel::giants
// Star Lift. Coordinates are in the common 160 x 120 city, with the
// middle 128 columns safe for the four-panel display. All action is timed
// from the first tremor, independent of render rate.
namespace pixel::giants {
struct Lift {
  static constexpr int length=19400,launch=12350,twinkle=13450;
  static constexpr int ground=107,center=65;
  static constexpr float pi=3.14159265f,turn=2*pi;
  Ink::Sheet sheet{};
  static int px(float x){return int(lroundf(x));}
  static float clamp(float x){return std::clamp(x,0.f,1.f);}
  static float u(int t,int a,int b){return clamp(float(t-a)/(b-a));}
  static float ease(float x){return x*x*(3-2*x);}
  static float ramp(int t,int a,int b){return ease(u(t,a,b));}
  static float par(float x){return 4*x*(1-x);}
  static int between(int x,int y,float f){return px(x+(y-x)*f);}
  static float dim(int t){return ramp(t,1210,2230)-ramp(t,17520,18740);}
  static uint32_t hash(uint32_t x){
    x^=x>>16; x*=0x7feb352du; x^=x>>15; x*=0x846ca68bu;return x^(x>>16);
  }
  static void gleam(Ink &g,int x,int y,int r,uint32_t c){
    if(r<=0)return;
    for(int k=0;k<r;k++){
      int h=(r-k)*(r-k)/(r*3);
      g.box(x-h,y-k,1+2*h,1,c);
      g.box(x-h,y+k,1+2*h,1,c);
      g.box(x-k,y-h,1,1+2*h,c);
      g.box(x+k,y-h,1,1+2*h,c);
    }
    if(r>=4){g.line(x-r/2,y,x+r/2,y,0xffffff);g.line(x,y-r/2,x,y+r/2,0xffffff);}
  }
  // Shake just the skyline. Preserve the clock, the sky and the road.
  struct Offset { int x,y; };
  static Offset rumble(Ink& g,int t){
    int sx=0,sy=0;
    for(int hit:{260,700,1140,1580,2020,2460,2900,3340,3780,7860,8530,9100}){
      int age=t-hit;
      if(age<0||age>=275)continue;
      const int power=hit>=7860?3:hit==700?2:1;
      const float fall=1-age/275.f;
      sx=px(power*fall*cosf(age*.047f));
      sy=px(power*fall*sinf(age*.065f));
    }
    if(t>=260&&t<1940){
      for(int i=0;i<15;i++){
        const int age=t-260-i*47;
        if(age<0||age>750)continue;
        const int x=39+(i*17)%94, y=85+int(hash(i)%22)-px(6*par(age/750.f));
        g.tint(x,y,0xffdd94,.85f*(1-age/750.f));
      }
    }
    return {sx,sy};
  }
  static void dust(Ink& g,int x,int age,int power){
    if(age<0||age>=500)return;
    float v=age/500.f;
    for(int i=0;i<12;i++){
      const int sign=(i&1)?1:-1;
      int dx=sign*px(4+(4+i*power)*v);
      int y=ground-px((2+int(hash(i)%6)*power*.65f)*par(v));
      int r=1+(power>1&&i%3==0);
      for(int a=-r;a<=r;a++)for(int b=-r;b<=r;b++)if(a*a+b*b<=r*r&&y+b<=ground)
        g.tint(x+dx+a,y+b,i%3?0xffba70:0xffebb5,(1-v)*.79f);
    }
  }
  static void shadow(Ink &g,int x,int w,float power){
    for(int i=-w;i<=w;i++){
      const float v=power*(1.f-i*i/float(w*w));
      g.tint(x+i,ground,0x0b0a1a,.85f*v);
      g.tint(x+i,ground-1,0x0b0a1a,.55f*v);
    }
  }
  static void impact(Ink &g,int x,int y,int age,int radius){
    if(age<0||age>=390)return;
    const float v=age/390.f;
    const int size=px(radius*(1-(1-v)*(1-v)));
    if(age<130)panorama::halo(g.p,x,y,radius,0xffca52,1.f-age/130.f);
    for(int j=0;j<12;j++){
      float a=turn*j/12+.25f;
      int len=px(size*(j%2?.78f:1.f));
      int inner=px(len*v);
      int ex=x+px(len*cosf(a)),ey=y+px(len*sinf(a));
      if(ey>=116)continue;
      if(age<245)g.line(x+px(inner*cosf(a)),y+px(inner*sinf(a)),ex,ey,j%2?0xff932d:0xffef99,age<120?2:1);
      if(j%3==0)gleam(g,ex,ey,px(4*(1-v)),0xffdf46);
    }
    if(age<115)gleam(g,x,y,px(9*(1-age/115.f)),0xffffd6);
  }
  static void blast(Ink &g,int t){
    if(t<4060||t>=6610)return;
    constexpr int x= center+19,y=ground-62;
    const float q=ramp(t,4060,5020)*(1-ramp(t,6230,6570));
    if(t<=5130){
      for(int i=0;i<19;++i){
        float s=((t+i*149)%530)/530.f;
        float a=i*2.39f+.85f*s;
        int r=px((1-s)*21);
        g.tint(x+px(cosf(a)*r),y+px(sinf(a)*r),0xff98e8,q);
      }
    }
    if(t>=5050){
      const int last=px(91*u(t,5050,5230)),first=px(92*u(t,6280,6490));
      const float strength=(.9f+.1f*sinf(t*.029f))*q;
      for(int d=first;d<last;d++){
        int cx=x+px(d*.57735f);
        int radius=px((2.3f+d*.045f+1.6f*par(((t/3-d+250)%66)/66.f))*strength);
        int edge=px(1.45f*sinf(d*.24f+t*.017f));
        for(int k=-radius-9;k<=radius+9;k++){
          int e=abs(k)-radius;
          if(e<=-2)g.dot(cx+k,y-d,abs(k)<2?0xffffff:0xffd5f8);
          else if(e<=0)g.dot(cx+k,y-d,0xff75cd);
          else if(e<=2+edge)g.dot(cx+k,y-d,0xff2489);
          else g.tint(cx+k,y-d,0xf43dfa,strength*.54f*(1-e/10.f));
        }
      }
      for(int j=0;j<17;j++){
        int d=((t-5050)/3+11*j)%98;
        if(d>last||d<first)continue;
        int cx=x+px(d*.57735f)+(j%2?1:-1)*(8+int(hash(j)%11));
        g.line(cx,y-d,cx-2,y-d+4,0xff85da);
      }
      for(int j=0;j<3;j++){
        const int d=((t-5050)/6+30*j)%90;
        if(d>last||d<first)continue;
        int cx=x+px(d*.57735f),cy=y-d;
        for(int k=0;k<40;k++){
          float a=k*turn/40;
          float dx=(6+d*.08f)*cosf(a),dy=3*sinf(a);
          g.dot(cx+px(.86f*dx-.5f*dy),cy+px(.5f*dx+.86f*dy),0xffdeee);
        }
      }
    }
    panorama::halo(g.p,x,y,20,0xff46cd,.86f*q);
    g.disk(x,y,px(5*q),0xff97da);
    g.disk(x,y,px(3*q),0xf5ffff);
    gleam(g,x,y,px(11*q),0xffedf5);
  }
  void place(Ink& g,int x,int y,int pivotX,int pivotY,float a,float scale,int reach){
    float c=cosf(a),s=sinf(a);
    int bound=px(reach*scale)+1;
    for(int j=std::max(-bound,-8-y);j<=std::min(bound,115-y);j++){
      int u=px(256*(pivotX+(-bound*c+j*s)/scale));
      int v=px(256*(pivotY+( bound*s+j*c)/scale));
      const int du=px(256*c/scale),dv=px(-256*s/scale);
      for(int i=-bound;i<=bound;i++,u+=du,v+=dv){
        int srcX=(u+128)>>8,srcY=(v+128)>>8;
        if(unsigned(srcX)>=Ink::sw||unsigned(srcY)>=Ink::sh)continue;
        uint16_t color=sheet.get(srcY*Ink::sw+srcX);
        if(color)g.dot(x+i,y+j,Panel::expand(color));
      }
    }
  }
  static void speedLine(Ink &g,int x,int y,int age){
    float v=clamp(age/710.f);
    for(int j=0;j<8;j++){
      const int reach=px((6+hash(j)%14)*v);
      const int ax=x+4*j-10,ay=y-6-j*4;
      g.line(ax,ay,ax+reach,ay-2*reach,j%2?0xffb954:0xfff0a3);
    }
  }
  static void sparkle(Ink&g,int t){
    const int age=t-twinkle;
    if(age<-100||age>850)return;
    const float v=ramp(age,-100,55)*(1-ramp(age,64,790));
    int x=65,y=19;
    panorama::halo(g.p,x,y,18,0xffbd4d,.88f*v);
    for(int i=0;i<8;i++){
      const float angle=i*turn/8+.15f;
      const float r=4+16*ramp(age,0,690);
      int a=x+px(r*cosf(angle)),b=y+px(r*sinf(angle));
      gleam(g,a,b,px(2.4f*v),i%2?0xffc549:0xffffff);
    }
    gleam(g,x,y,px(11*v),0xffcf45);
    gleam(g,x,y,px(8*v),0xfffee5);
  }
  void cast(Ink &g,int t);
};

inline void Lift::cast(Ink &g,int t){
  if(t<0||t>=length)return;
  // Seven contacts, one every 440 ms. Track the incoming jumper after planting.
  const float steps=std::min(7.f,std::max(0.f,(t-700)/440.f));
  const int dx=center-84+px(steps*12);
  const int hit=t>=9100?9100:t>=8530?8530:7860;
  const float recover=hit==9100?0.f:ramp(t,hit+170,hit+445);
  const float flat=t<7860?0.f:(hit==7860?0.f:.25f)+
    (hit==7860?1.f:.75f)*ramp(t,hit,hit+95)-recover*.75f;
  float aim=ramp(t,3900,4360)-ramp(t,6380,6710)+
    .76f*(ramp(t,6770,7050)-ramp(t,7730,7860));
  float charge=ramp(t,4120,5000)-ramp(t,6230,6510);
  if(t<9850)shadow(g,dx,22,1-ramp(t,9550,9850));
  for(int j=0;j<7;j++)dust(g,center-72+j*12,t-(1140+j*440),1);
  if(t>=700&&t<9550){
    rex(g,dx,ground,t<3780?steps*pi:-1,aim,flat,charge,t);
    blast(g,t);
  }
  if(t>6740&&t<7230){
    const int h=px(7*ramp(t,6740,6860)*(1-ramp(t,7070,7230)));
    if(h){
      g.box(70,32-h,3,h,0xffdb51);
      g.box(70,34,3,2,0xffffad);
      g.dot(70,32-h,0xfffee1);
    }
  }
  if(t<7150)return;
  // A diagonal leap from outside the upper-right edge. The knuckles
  // reach the head first. Knees bend on landing, then two faster punches.
  const float leap=u(t,7150,7860);
  const float sink=ramp(t,7860,7960)-ramp(t,7980,8220);
  constexpr int landing=111;
  int mx=landing,fy=ground;
  int hx=mx-25,hy=fy-35;
  float crouch=sink;
  bool palm=false,turnRight=false,grin=false;
  float walk=-1;
  if(t<7860){
    hx=between(170,77,leap);hy=between(-12,52,.6f*leap+.4f*leap*leap);
    speedLine(g,hx,hy,t-7150);
    sheet.clear();
    Ink tmp{g.p,&sheet};
    const float bank=1-ramp(t,7690,7860);
    const int reach=landing-77,knuckle=17+px(19*bank);
    monkey(tmp,48,72,.55f*bank,48-reach,knuckle,false,false,-1,t,false);
    place(g,hx,hy,48-reach,knuckle,-bank*.91f,1,86);
    return;
  }else if(t<9550){
    int next=hit==7860?8530:9100;
    const float lift=hit==9100?0.f:ramp(t,hit+95,hit+390);
    const float strike=hit==9100?0.f:ramp(t,next-150,next);
    float swing=lift-strike;
    hx=77+px(12*swing+7*par(swing));
    hy=(hit==7860?52:59)+px((hit==7860?27:20)*ramp(t,hit,hit+95))
       -px(43*lift)+px(23*strike);
    crouch=clamp(sink+.78f*flat);
    if(hit==9100){
      float reach=ramp(t,9200,9550);
      hx=77+px(12*par(reach));
      hy=between(79,84,reach)-px(9*par(reach));
    }
  }else{
    mx=91;
    if(t>=14180){
      const float wave=ramp(t,14180,14450)-ramp(t,15830,16000);
      const float tilt=sinf((t-14450)*turn/556.f);
      palm=t>14280&&t<15960;
      hx=between(mx-21,mx-26+px(6*tilt),wave);
      hy=between(ground-16,ground-43+px(2*tilt*tilt),wave);
      grin=true;
    }
    if(t>=16000){
      const float travel=(t-16000)*24.f/560;
      turnRight=true;
      mx=91+px(travel);
      walk=travel*turn/24;
      hx=mx-18+px(7*cosf(walk));hy=ground-17-px(2*fabsf(sinf(walk)));
    }
  }
  shadow(g,mx,21,leap*leap);
  monkey(g,mx,fy,crouch,hx,hy,palm,turnRight,walk,t,grin);
  if(t>=7860&&t<9600){
    int age=t-hit;
    impact(g,77,hit==7860?53:61,age,hit==7860?25:18);
    dust(g,79,age-75,hit==7860?3:2);
    if(age>180&&age<460){
      for(int j=0;j<3;j++){
        float a=j*turn/3+age*.009f;
        gleam(g,60+px(15*cosf(a)),65+px(4*sinf(a)),3,0xffde55);
      }
    }
  }
  sparkle(g,t);
}
} // namespace pixel::giants
namespace pixel::giants {
// The atlas bakes both blocks together. Reconstruct the nearer roofline
// from town.buildings and panorama.sides, keeping live glass and street lights.
struct Roofs {
  int8_t roof[160]{};
  Roofs(){
    auto fill=[&](int x,int width,int y){std::fill_n(roof+x,width,int8_t(y));};
    constexpr int width[]={8,9,8,6,9,6,11,8,6,9,8,7,8,10,7,8};
    constexpr int height[]={14,24,16,10,20,14,28,18,12,22,16,10,16,26,14,20};
    for(int b=0,x=16;b<16;x+=width[b++]){
      int w=width[b],y=116-height[b],m=x+w/2;
      fill(x,w,y);
      if(b==1||b==6||b==13){
        fill(x+2,w-4,y-2);fill(m-1,3,y-4);roof[m]=y-(b==6?10:7);
      }else if(b==4||b==7||b==9||b==15){
        fill(x+2,4,y-2);roof[x+w-2]=y-4;
      }else if(b==2||b==10||b==12){
        fill(x+1,w-4,y-1);fill(x+1,2,y-3);
      }
    }
    for(int x:{0,9,144,151}){
      int w=(x==0||x==151)?9:7;
      int y=x==0?98:x==9?93:x==144?103:91;
      fill(x,w,y);fill(x+2,w-4,y-2);
      if(x==9||x==151)roof[x+2]=y-5;
    }
  }
  bool inFront(int x,int y)const{
    if(y>=roof[x])return true;
    return x>=18&&x<138&&y>=96&&panorama::groves[60+y-96][x-18];
  }
};
}
namespace pixel::giants {
struct Point {
  float x,y;
  Point operator+(Point b)const{return {x+b.x,y+b.y};}
  Point operator-(Point b)const{return {x-b.x,y-b.y};}
  Point operator*(float f)const{return {x*f,y*f};}
};
inline Point mix(Point a,Point b,float f){return a+(b-a)*f;}
struct Body {
  // Pose measured from the torso, 28 pixels above the feet.
  Point center{65,95};
  float angle=0,flat=1,scale=1,look=0;
  Point joint(float x,float h)const{
    const float c=cosf(angle),s=sinf(angle),y=(28-h)*(1-.56f*flat);
    return center+Point{x*c-y*s,x*s+y*c}*scale;
  }
  void grip(Point hand,float x,float h){center=center+(hand-joint(x,h));}
};
struct Rig:Lift {
  void drawBody(Ink& g,int t,const Body &b){
    if(b.scale<.045f)return;
    sheet.clear();
    Ink tmp{g.p,&sheet};
    rex(tmp,48,72,-1,b.look,b.flat,0,t);
    place(g,px(b.center.x),px(b.center.y),48,72-px(28*(1-.56f*b.flat)),
          b.angle,b.scale,54);
  }
};
}
namespace pixel::giants {
// A heavy two-handed rack, a short free toss and a second, independent
// impulse from the rising glove. Keep the two contacts on exact frames.
struct Combo:Rig {
  static constexpr int toss=12120,hit=13200,leave=13280,bell=14610;
  static constexpr int delay=bell-Lift::twinkle,length=Lift::length+delay;
  static int sceneTime(int t){
    return t<11400?t:t>=hit?t-delay:11400+(t-11400)*(hit-delay-11400)/(hit-11400);
  }
  static int shakeTime(int t){
    return t>=hit&&t<hit+280?9100+t-hit:sceneTime(t);
  }
  static float air(int t){return u(t,toss,hit);}
};
}
namespace pixel::giants {
// Shoulder carry, half somersault and rising punch, in native panel pixels.
struct Flip:Combo {
  static constexpr int start=9360,grip=10040;
  static constexpr Point contact{69,74};
  struct Pose {
    float hip=111,pitch=0,bend=.78f,jump=0,step=-1;
    Point gold{77,84},bare{131,94};
    bool open=false;
    float brace=0;
    Point joint(float x,float y)const{
      float c=cosf(pitch),s=sinf(pitch);
      return {hip+x*c-y*s,ground-19+9*bend-jump+x*s+y*c};
    }
  };
  static void pickup(int t,Pose &m,Body &d){
    // As the body rolls onto its side the two hands reach different bones.
    // Plant both hands first. Shoulders, hips and feet then straighten together.
    const float lie=ramp(t,start+210,grip),step=ramp(t,start,9930);
    const float stand=ramp(t,10120,11000),weight=par(ramp(t,11000,11360));
    const float dip=ramp(t,11400,11800),push=u(t,11800,toss);
    const float thrust=push*push,tip=push*push*(2-push);
    m.hip=111-10*step-17*stand+5*dip+10*tip;
    m.step=turn*(step*.63f+stand*.37f);
    m.bend=.78f+.22f*step-.97f*stand+.21f*weight+.96f*dip-.97f*tip;
    m.pitch=-.81f*step+.81f*stand+.09f*dip-.41f*tip;
    m.jump=5*thrust;
    d.flat=1-.6f*lie-.4f*stand;
    d.center={65+1*lie+17*stand-5*dip-10*tip,
              95-15*lie-39*stand+3*weight+21*dip+6*push-12*thrust};
    d.angle=1.28f*lie+.22f*stand-.05f*weight-.22f*dip-1.28f*tip;
    Point feet=d.joint(7,6),nape=d.joint(12,43);
    float release=ramp(t,9200,9550);
    Point old={77+12*par(release),79+5*release-9*par(release)};
    float reach=ramp(t,start,grip-130);
    m.gold=mix(old,feet,reach)+Point{-6,-5}*par(reach);
    const float catchHead=ramp(t,start,9780);
    m.bare=mix({131,94},nape,catchHead)+Point{-3,-10}*par(catchHead);
    m.brace=ramp(t,9800,grip);
  }
  static void arc(Body &d,float f){
    // Feet trail the push, then pass over the head. Angles are measured
    // from upright. The entire tumbling figure stays at its original scale.
    d.center={68+9*f,56-112*f+100*f*f};
    d.angle=-pi*f-.23f*sinf(turn*f);
    d.flat=0;
    d.look=.28f*par(f);
  }
  static void punch(int t,Pose &m){
    const float withdraw=ramp(t,toss,toss+450),step=ramp(t,toss,12760);
    const float coil=ramp(t,12520,12960),drive=u(t,12960,hit);
    float spring=u(t,leave,13520);
    const float land=ramp(t,13520,13840),recoil=par(ramp(t,13700,14100));
    const float settle=ramp(t,13640,14560);
    const float rise=1-(1-spring)*(1-spring);
    m.hip=99+18*step-10*ease(drive)-15*rise-settle;
    m.pitch=-.32f+.30f*step+.25f*coil-.52f*ease(drive)+.2f*rise+.09f*settle;
    m.step=turn*step;
    m.bend=.02f+.58f*withdraw+.4f*coil-.24f*drive-.76f*rise+.7f*recoil;
    m.jump=5*(1-withdraw)+30*(rise-land);
    m.brace=1-ramp(t,toss,toss+105);
    m.open=t<toss+235;
    m.bare=mix(m.bare,{127,84},withdraw)+Point{3,-7}*par(withdraw);
    m.bare=mix(m.bare,{124,91},coil);
    m.bare=mix(m.bare,{116,85},ease(drive));
    m.bare=mix(m.bare,{116,68},rise);
    m.bare=mix(m.bare,{111,90},land);
    m.gold=mix(m.gold,{91,81},withdraw)+Point{-3,6}*par(withdraw);
    m.gold=mix(m.gold,{94,96},coil);
    m.gold=mix(m.gold,{69,81},ease(drive))+Point{-5,4}*par(drive);
    m.gold=mix(m.gold,{70,17},rise)+Point{-2,0}*par(rise);
    m.gold=mix(m.gold,{65,54},land);
    m.gold=mix(m.gold,{70,91},settle)+Point{-6,0}*par(settle);
  }
  static void launchBody(Body &d,int t){
    float f=u(t,leave,bell);
    float depth=1-powf(1-f,2.4f)/(1+5*f);
    d.center=mix({77,44},{65,19},depth)+Point{-28,-9}*par(depth);
    d.angle=-pi-.85f*depth;
    d.scale=.03f+.97f*(1-depth);
    d.look=.15f*par(depth);
  }
  static void pose(int t,Pose &m,Body &d){
    pickup(std::min(t,toss),m,d);
    if(t>=toss){arc(d,air(t));punch(t,m);}
    if(t>=leave)launchBody(d,t);
  }
  // The upper body pivots around the pelvis. Both shoulder sockets and the
  // neck rotate with it. Arms and legs follow their own contacts in world space.
  void torso(Ink &g,const Pose &m){
    using namespace orchard;
    const Point root=m.joint(0,0),socket=m.joint(13,-14);
    const int base=px(m.hip),floor=ground-px(m.jump);
    for(int dir:{1,-1})leg(g,base,px(root.y),floor,dir,-1,m.bend,m.step);
    arm(g,px(socket.x),px(socket.y),px(m.bare.x),px(m.bare.y),1,false);
    sheet.clear();
    Ink tmp{g.p,&sheet};
    const int x=48,y=29,cx=x-3;
    tmp.oval(x,y+25,17,17,ink);tmp.oval(x,y+25,16,16,coat);
    tmp.oval(x,y+19,18,11,fur);tmp.oval(x,y+22,17,11,coat);
    tmp.oval(cx,y+28,9,10,night);tmp.oval(cx,y+28,8,9,fur);
    for(int i:{-1,1}){
      int n=cx+i*6;
      tmp.oval(n,y+24,7,6,night);tmp.oval(n,y+23,7,5,skin);
      tmp.line(n-3,y+21,n+2,y+20,light,2);
      tmp.line(n-i*3,y+30,n+i,y+30,coat);
      tmp.line(n-i*3,y+33,n,y+33,coat);
    }
    for(int i=0;i<2;i++)tmp.line(cx+5+3*i,y+20,cx+2+3*i,y+25,pale);
    place(g,px(root.x),px(root.y),x,y+34,m.pitch,1,44);
  }
  void face(Ink &g,int t,const Pose &m){
    // Keep his chin over the load as he leans in, then tuck under it.
    Point neck=m.joint(-2-px(2*m.bend),-24);
    float lift=7*ramp(t,start,grip)*(1-ramp(t,10180,10640));
    sheet.clear();
    Ink tmp{g.p,&sheet};
    orchard::head(tmp,48,30,-1,t,false);
    place(g,px(neck.x),px(neck.y-lift),48,40,m.pitch*.65f,1,18);
  }
  static void grips(Ink& g,const Pose &m){
    using namespace orchard;
    const Point socket=m.joint(-13,-14);
    const int x=px(m.gold.x),y=px(m.gold.y);
    arm(g,px(socket.x),px(socket.y),x,y,-1,m.open);
    if(m.brace<.1f)return;
    // Show fingers wrapping from underneath both the ankles and the nape.
    int ax=px(m.bare.x),ay=px(m.bare.y);
    g.oval(ax,ay,6,5,ink);g.oval(ax,ay,5,4,fur);
    for(int j=0;j<3;j++){
      int l=ax-4+3*j,h=ay-px(m.brace*(j==1?7:5));
      g.line(l+1,ay,l,h,skin,3);
      g.line(l,h,l+1,h,light);
      g.line(l+1,h+1,l+1,ay-1,coat);
    }
    for(int j=0;j<3;j++){
      int l=x-6+4*j,h=y-5-px(m.brace*(j==1?5:3));
      g.line(l,y-4,l,h,ink,5);
      g.line(l,y-4,l,h,gold,3);
      g.box(l-1,h-1,2,2,lit);
      g.dot(l+1,h+2,bronze);
    }
  }
  static void streaks(Ink& g,int t,const Pose &m){
    if(t<12960||t>13680)return;
    float strength=ramp(t,12960,hit)*(1-ramp(t,13420,13680));
    for(int k=0;k<6;k++){
      int x=px(m.gold.x)+k*3-8,y=px(m.gold.y)+5;
      int len=px(strength*(t<leave?23:55)*(1.f-.13f*std::abs(k-2)));
      for(int i=0;i<len;i++)
        g.tint(x+i*i/145,y+i,k%2?0xff932d:0xffe98e,.83f*(1.f-i/float(len)));
    }
  }
  static void shock(Ink &g,int t){
    const int age=t-hit;
    if(age<0||age>400)return;
    const int x=px(contact.x),y=px(contact.y);
    if(age<40){
      // One ink-and-gold contact frame with a single white point of impact.
      // No full-screen white flash. Near roofs are composited afterwards.
      for(int j=0;j<116;j++)for(int i=0;i<160;i++){
        auto c=g.p.at(i,j);
        unsigned r=c>>16,b=c&255;
        if(!c)g.dot(i,j,0x100d22);
        else if(!g.p.at(i+1,j)||!g.p.at(i,j+1))g.dot(i,j,0xffebd8);
        else if(r>160&&b<88)g.dot(i,j,0xffdb4d);
        else if(r>174&&b>104)g.dot(i,j,0xff87cb);
        else g.dot(i,j,r>68?0x946596:0x08051a);
      }
      for(int k=0;k<24;k++){
        float a=k*turn/24+.11f;
        int reach=26+int(hash(39+k)%54);
        int from=13+int(hash(k)%15);
        const int tipX=x+px(reach*cosf(a)),tipY=y+px(reach*sinf(a));
        for(int w=-(k%3==0);w<=(k%3==0);w++)
          g.line(x+px(from*cosf(a)-w*sinf(a)),y+px(from*sinf(a)+w*cosf(a)),
                 tipX,tipY,k%2?0xf8ce60:0xffebd8);
      }
      gleam(g,x,y,22,0xffda49);
      gleam(g,x,y,14,0xffffff);
      return;
    }
    impact(g,x,y,age-40,41);
    float q=(age-40)/360.f;
    for(int k=0;k<180;k++){
      if(k%45>36)continue;
      float a=turn*k/180,r=7+46*(2*q-q*q);
      g.tint(x+px(r*cosf(a)),y+px(r*(.4f*sinf(a)+.11f*cosf(a))),0xffec94,1-q);
    }
  }
  void cast(Ink &g,int t){
    if(t<start||t>=14180+delay){Lift::cast(g,sceneTime(t));return;}
    Pose m;
    Body d;
    pose(t,m,d);
    if(t>=leave&&t<bell){
      for(int k=1;k<14;k++){
        Body point;
        launchBody(point,t-12*k);
        g.tint(px(point.center.x)+k%3,px(point.center.y),0xffcf5a,(14-k)*.055f);
      }
    }
    if(t>=hit&&t<hit+40){
      std::fill_n(g.p.pixels,160*116,0);
      if(g.sky)std::fill_n(g.sky,8*128,0x100d22u);
    }
    torso(g,m);
    if(t<bell){
      drawBody(g,t,d);
      // Pick up a thin reflected highlight on the feet during the flip.
      if(t>=toss&&t<hit){
        const float strength=.70f*par(air(t));
        constexpr uint32_t c=slate::ink;
        constexpr uint32_t contour=Panel::expand((c>>8&0xf800)|(c>>5&0x07e0)|(c>>3&31));
        for(int y=47;y>0;y--)for(int x=25;x<110;x++)
          if(g.p.at(x,y)==contour&&g.p.at(x,y-1)!=contour)
            g.tint(x,y,0xd78bc6,strength*(1-y/48.f));
      }
    }
    face(g,t,m);
    streaks(g,t,m);
    grips(g,m);
    if(t>12660&&t<13060)
      gleam(g,px(m.gold.x)-5,px(m.gold.y)-5,px(6*par(u(t,12660,13060))),0xfff9c2);
    shock(g,t);
    dust(g,91,t-13840,2);
    if(t>=leave&&t<bell)
      gleam(g,px(d.center.x),px(d.center.y),px(3*ramp(t,bell-570,bell-80)),0xffee8b);
    sparkle(g,t-delay);
  }
};
} // namespace pixel::giants
namespace pixel::giants {
inline constexpr int duration=Flip::length;
inline constexpr bool selected(uint32_t key){return (key&255u)==17u;}

// Draw a displaced district twice, restoring just the near buildings and
// foliage on the second pass. The sky and moon never move with these pixels.
struct District {
  Panel &p;
  const Style &style;
  const Roofs &roofs;
  int dx,dy,trees;
  bool front=false;
  bool visible(int x,int y)const{
    if(unsigned(x)>=160||y<78||y>=116)return false;
    return !front || y>=roofs.roof[x] ||
      (x>=18&&x<138&&y>=96&&panorama::groves[trees+y-96][x-18]);
  }
  void dot(int x,int y,uint32_t c){
    if(!visible(x,y))return;
    const int x0=x?x+dx:0,x1=x==159?159:x+dx;
    const int y0=y+dy,y1=y==115?115:std::min(y0,115);
    for(int v=y0;v<=y1;++v)for(int u=x0;u<=x1;++u)p.dot(u,v,c);
  }
  uint32_t at(int x,int y)const{return p.at(x+dx,y+dy);}
  void tint(int x,int y,uint32_t c,float a){if(visible(x,y))dot(x,y,Panel::blend(at(x,y),c,a));}
  void box(int x,int y,int w,int h,uint32_t c){
    for(int j=0;j<h;++j)for(int i=0;i<w;++i)dot(x+i,y+j,c);
  }
};

struct Player {
  int previous=-1;
  static void reflect(Panel& p,uint32_t *sky){
    for(int j=0;j<116;++j)std::reverse(p.pixels+j*160,p.pixels+(j+1)*160);
    if(sky)for(int j=0;j<8;++j)std::reverse(sky+j*128,sky+(j+1)*128);
  }
  int sample(int age){
    int t=age;
    // Both displays can present fewer than 25 frames a second. Show the
    // single impact frame on crossing, even when the 40ms slot was skipped.
    if(age>=Flip::hit&&age<Flip::hit+230){
      if(previous<Flip::hit||previous>age)t=Flip::hit;
      else if(age<Flip::hit+40)t=Flip::hit+40;
    }
    previous=age;
    return t;
  }
  float draw(Panel &p,uint32_t now,int age,bool mirror,int month,float altitude,
             uint32_t *sky=nullptr){
    static Flip actors;
    static const Roofs roofs;
    const int t=sample(age),shake=Flip::shakeTime(t);
    const float fade=Flip::dim(Flip::sceneTime(t));
    Ink ink{p,nullptr,sky};
    const auto offset=Flip::rumble(ink,shake);
    const int season=month>=1&&month<=12?month%12/3:2;
    District town{p,p.style,roofs,mirror?-offset.x:offset.x,offset.y,season*20};
    const auto drawTown=[&](){
      panorama::district(town,now,panorama::ease((altitude+8)/22),month,
                         .1f*cityWind(p.style.wind,p.style.windDir));
    };
    if(p.style.city)drawTown();
    const float beam=Flip::ramp(shake,4120,5010)-Flip::ramp(shake,6250,6650);
    float flash=0;
    for(int at:{7860,8530,9100})
      if(shake>=at&&shake<at+280)flash=1-Flip::ramp(shake,at,at+280);
    if(fade>0)for(int y=13;y<116;++y){
      const float mist=panorama::ease((y-12)/73.f);
      for(int x=0;x<160;++x){
        const int row=y-78-town.dy;
        const bool block=unsigned(row)<38&&panorama::facades[row][std::clamp(x-town.dx,0,159)];
        p.tint(x,y,block?0x291e45:0x76548c,fade*(block?.12f:.56f*mist));
        if(beam>0||flash>0){
          float spill=panorama::unit(1-std::abs(x-80)/85.f)*mist;
          if(beam>0)p.tint(x,y,0xff469b,spill*beam*(block?.25f:.36f));
          if(flash>0)p.tint(x,y,0xffb13a,spill*flash*.46f);
        }
      }
    }
    if(mirror)reflect(p,sky);
    actors.cast(ink,t);
    if(mirror)reflect(p,sky);
    town.front=true;
    if(p.style.city)drawTown();
    return 1-fade;
  }
};
} // namespace pixel::giants
