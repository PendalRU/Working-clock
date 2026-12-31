#pragma once
#include <cstdint>

namespace quad {
struct Point { int x,y; };

// Coordinates as seen from the LEDs. Clockwise ring TL, TR, BR, BL.
// Panel numbers follow the cable and never change when the view changes.
struct Layout {
  int first=0;
  bool counterclockwise=false;
  int turn[4]={};
  int whole=0;

  int corner(int index) const {
    return (first + (counterclockwise ? 3 : 1)*index) & 3;
  }
  static constexpr int wireX(int index) {
    // Bits shifted first travel furthest. The panel at the ESP gets the last 64.
    return (3-index)*64;
  }
  // Sample the original image by undoing a clockwise image rotation.
  static constexpr Point undo(Point p,int turns,int last) {
    switch(turns & 3) {
      case 1:return {p.y,last-p.x};
      case 2:return {last-p.x,last-p.y};
      case 3:return {last-p.y,p.x};
      default:return p;
    }
  }
  static constexpr Point origin(int c) {
    return {c==1 || c==2 ? 64 : 0, c>=2 ? 64 : 0};
  }
  Point source(int index,int x,int y) const {
    const Point o=origin(corner(index)), t=undo({x,y},turn[index],63);
    return undo({o.x+t.x,o.y+t.y},whole,127);
  }

  // Large cable number, intended corner and a white UP arrow. The four
  // amber arcs form a single circle only when the corners and turns agree.
  uint32_t testPixel(int index,int u,int v) const {
    const int c=corner(index);
    const auto p=undo({u,v},turn[index],63);
    const int x=p.x,y=p.y;
    constexpr uint32_t colors[]={0x43d9ff,0xff9637,0xbb84ff,0x42eb9f};
    constexpr uint8_t font[][5]={
      {2,6,2,2,7},{7,1,7,4,7},{7,1,7,1,7},{5,5,7,1,1},
      {7,2,2,2,2},{6,5,6,5,6},{4,4,4,4,7},{6,5,6,5,5} // T B L R
    };
    const Point o=origin(c);
    const int dx=2*(x+o.x)-127,dy=2*(y+o.y)-127;
    const int d=dx*dx+dy*dy;
    if(d<=6*6 || (d>=17*17 && d<=21*21))return 0xffc258;
    if(x==0 || x==63 || y==0 || y==63)return 0x37536e;
    if(y>=6 && y<19 && ((y<14 && x>=37-y && x<=26+y) || (x>=30 && x<=33)))
      return 0xe9f8ff;
    if(x>=26 && x<38 && y>=23 && y<43 &&
       (font[index][(y-23)/4] & (4>>((x-26)/4))))return colors[index];
    if(x>=25 && x<39 && y>=48 && y<58 && ((x-25)%8)<6) {
      const int letter=x<33 ? 4+(o.y!=0) : 6+(o.x!=0);
      if(font[letter][(y-48)/2] & (4>>(((x-25)%8)/2)))return 0xc3e6ff;
    }
    return 0;
  }

  // One short strip at a time, with no second 128x128 framebuffer.
  // ESPHome's non-LVGL COLOR_BITNESS_888 takes tightly packed B, G, R.
  template<class Sample,class Correct,class Write>
  void paint(bool test,Sample sample,Correct correct,Write write) const {
    uint8_t bgr[64*3];
    for(int n=0;n<4;++n) {
      const auto a=source(n,0,0),b=source(n,1,0),d=source(n,0,1);
      for(int y=0;y<64;y++) {
        int sx=a.x+(d.x-a.x)*y, sy=a.y+(d.y-a.y)*y;
        for(int x=0;x<64;x++,sx+=b.x-a.x,sy+=b.y-a.y) {
          const uint32_t color=test ? correct(testPixel(n,x,y),x,y)
                                    : correct(sample(sx,sy),sx,sy);
          bgr[3*x]=uint8_t(color);
          bgr[3*x+1]=uint8_t(color>>8);
          bgr[3*x+2]=uint8_t(color>>16);
        }
        write(wireX(n),y,bgr);
      }
    }
  }
};
} // namespace quad
