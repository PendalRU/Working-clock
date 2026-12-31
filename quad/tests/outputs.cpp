// Exercise the exact ESPHome scanline adapter with simulated select values,
// a 256x64 shift chain and four panels mounted at different angles.
#include "QuadLayout.hpp"
#include "QuadColor.hpp"
#include "QuadFace.hpp"
#include <array>
#include <cassert>
#include <cstdio>
#include <optional>

namespace display { enum class ColorBitness { COLOR_BITNESS_888 }; }
struct Select {
  int value=0;
  std::optional<int> active_index() const { return value; }
};
Select chain_first,chain_direction,turn_panel_1,turn_panel_2,turn_panel_3,turn_panel_4,orientation;
struct Bus {
  uint32_t wire[64][256]{};
  void draw_pixels_at(int x,int y,int w,int h,const uint8_t *bgr,display::ColorBitness bits,bool endian){
    assert(w==64 && h==1 && bits==display::ColorBitness::COLOR_BITNESS_888 && !endian);
    for(int u=0;u<w;++u,bgr+=3)
      wire[y][x+u]=uint32_t(bgr[2])*65536+bgr[1]*256+bgr[0];
  }
} it;
quad::Face renderer;
pixel::Panel image;
pixel::Panel *art=&image;
crew::Canvas screen;
using Frame=std::array<uint32_t,128*128>;
quad::ColorOutput level;
struct PanelControl {
  int step=0;
  void set_brightness(uint8_t v){step=v;}
} panel;
int previous=-1;

Frame capture(bool native,bool aligning){
#define id(key) key
#include "output.inc"
#undef id
  assert(panel.step==level.driver && previous==level.driver);
  // Physical panel mounts, in IN->OUT order. Independent of chosen direction.
  constexpr int compensation[]={0,1,2,3};
  Frame frame{};
  for(int y=0;y<128;++y)for(int x=0;x<128;++x){
    const int cell=(x/64)+2*(y/64);
    constexpr int cable[][4]={{0,1,3,2},{0,3,1,2}};
    const int n=cable[chain_direction.value][cell];
    int u=x%64,v=y%64;
    for(int k=0;k<compensation[n];++k){const int old=u;u=63-v;v=old;}
    frame[y*128+x]=it.wire[v][(3-n)*64+u];
  }
  return frame;
}

// Convert the signal back to screen sRGB for the local preview. The wire
// bytes are precompensated for LED duty and would look too dim on a PC.
static uint32_t preview(uint32_t wire){
  auto srgb=[](uint8_t channel)->uint32_t{
    const float energy=(channel*127/255)*64.f/level.light[255];
    const float s=energy<=.0031308f?12.92f*energy:1.055f*powf(energy,1/2.4f)-.055f;
    return std::min(255,int(255*s+.5f));
  };
  return srgb(wire>>16)<<16 | srgb(wire>>8)<<8 | srgb(wire);
}

int main(){
  level.set(8.4f);
  turn_panel_1.value=0;turn_panel_2.value=1;
  turn_panel_3.value=2;turn_panel_4.value=3;
  crew::View face;
  face.live={20,59,57,30,12,3};
  face.outsideTemp=9;face.horizon.valid=true;
  face.horizon.sun={-5,240,35};face.horizon.moon={12,105,24};
  face.moon=.65f;face.lanterns=true;
  quad::Inputs i;
  i.now=85500;i.t=57100;i.minute=28943279;
  i.neighbour={21,0};i.rare=false;i.traffic=false;
  renderer.render(image,face,i);
  for(int j=0;j<4096;++j)screen.pixels[j]=j*123;
  Frame photos[3];
  for(int direction=0;direction<2;++direction){
    chain_direction.value=direction;
    orientation.value=0;
    photos[direction]=capture(false,true);
    for(int r=0;r<4;++r){
      orientation.value=r;
      assert(capture(true,true)==photos[direction]);
      const auto native=capture(true,false), card=capture(false,false);
      if(r==0)photos[2]=native;
      for(int y=0;y<128;++y)for(int x=0;x<128;++x){
        int u=x,v=y;
        for(int k=0;k<r;++k){const int old=u;u=63+64-v;v=old;}
        assert(native[v*128+u]==level.apply(renderer.at(image,x,y),x,y));
        assert(card[v*128+u]==level.apply(screen.pixels[(y/2)*64+x/2],x,y));
      }
    }
  }
  assert(photos[0]!=photos[1]);
  // Three front views side by side, with a small simulated LED pitch.
  constexpr int side=128*3, gap=16;
  for(int y=-gap;y<side+gap;++y)for(int x=-gap;x<3*(side+gap);++x){
    const int col=x/(side+gap),u=x%(side+gap);
    uint32_t rgb=0x101923;
    if(u>=0 && u<side && y>=0 && y<side){
      rgb=preview(photos[col][y/3*128+u/3]);
      if(u%3==2 || y%3==2)rgb=0x070b10;
    }
    std::putchar(rgb>>16);std::putchar(rgb>>8);std::putchar(rgb);
  }
}
