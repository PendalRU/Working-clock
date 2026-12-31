#include "Streets.hpp"
#include <cassert>
#include <cstdio>
#include <cstring>

using namespace crew::street;

struct Layer {
  uint32_t pixels[14][64]{};
  void dot(int col,int row,uint32_t color){
    assert(col>=0 && col<64);
    assert(row>=ground-13 && row<=ground);
    assert(color>0 && color<=0xffffff);
    pixels[row-(ground-13)][col]=color;
  }
  bool operator==(const Layer& other) const {
    return !std::memcmp(pixels,other.pixels,sizeof(pixels));
  }
};

static void seasons(){
  auto paint=[](int month,uint32_t ms=0,bool snow=false){
    Layer layer;
    trees(layer,month,ms,snow);
    return layer;
  };
  assert(paint(0)==Layer{} && paint(13)==Layer{});
  assert(paint(4)==paint(3) && !(paint(5)==paint(6)));
  assert(paint(7)==paint(6) && !(paint(8)==paint(9)));
  assert(paint(10)==paint(11) && !(paint(11)==paint(12)));
  assert(paint(12)==paint(1) && !(paint(2)==paint(3)));
  assert(paint(1)==paint(1,9300));
  assert(paint(1,0,true)==paint(3,12000,true));
  assert(!(paint(1,0,true)==paint(1)));
  for(int m:{4,7,10}){
    assert(!(paint(m)==paint(m,7600)));
    bool shed=m!=7;
    // Petals and leaves land on the paving, on opposite sides.
    auto left=paint(m,10900),right=paint(m,5100);
    assert(bool(left.pixels[13][20])==shed && bool(right.pixels[13][39])==shed);
  }
  for(int month=1;month<=12;++month){
    for(uint32_t t=0;t<=16000;t+=50){
      auto layer=paint(month,t);
      for(int y=0;y<14;++y)for(int x=0;x<64;++x){
        if(layer.pixels[y][x])assert((x>=9 && x<=21) || (x>=38 && x<=48));
      }
      assert(layer.pixels[13][13] && layer.pixels[13][45]);
    }
    paint(month,UINT32_MAX);
  }
}

static void traffic(){
  for(int kind=-1;kind<=3;++kind){
    int span=duration(kind);
    int last=-1,frames=0;
    for(int age=-50;age<=span+50;age+=50){
      Layer right,left;
      drive(right,kind,age);
      drive(left,kind,age,false);
      int x0=64,x1=-1,y0=14;
      for(int y=0;y<14;++y)for(int x=0;x<64;++x){
        assert(right.pixels[y][x]==left.pixels[y][63-x]);
        if(!right.pixels[y][x])continue;
        if(x<x0)x0=x;
        if(x>x1)x1=x;
        if(y<y0)y0=y;
      }
      if(age<=0 || age>=span){
        assert(right==Layer{});
        continue;
      }
      if(x1<0)continue;
      ++frames;
      assert(x1>=last && x1-last<=1);
      last=x1;
      if(age==span/2){
        assert(x1-x0+1==(kind==0?16:kind==1?22:15));
        assert(14-y0>=(kind==0?8:kind==1?10:13));
        assert(!right.pixels[13][32]); // clearance beneath the chassis
        assert(!right.pixels[y0][x0]); // transparent sky at the top corner
        assert(right.pixels[13][x0+(kind==2?2:3)]);
      }
    }
    if(span)assert(frames>=span/50-3 && last==63);
  }
}

int main(){
  traffic();
  seasons();
  printf("Street traffic, pedals, transparent gaps, seasonal trees and shedding stay in rows %d..%d\n",
         ground-13,ground);
}
