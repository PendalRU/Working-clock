#include "CityLife.hpp"
#include <cassert>
#include <cstdio>

using namespace crew;

template<int W,int H,class T> void shift(){
  static T screen[W*H];
  for(int n=0;n<8;++n)for(int offset:{-1,0,75,76,139,140}){
    for(int i=0;i<W*H;++i)screen[i]=T(i+1);
    DinoSteps impact(DinoSteps::first+n*DinoSteps::period+offset);
    impact.shake<W,H>(screen);
    for(int i=0;i<W*H;++i){
      int pos=i;
      if(offset>=0 && offset<76)pos=i<W?-1:i-W;
      if(offset>=76 && offset<140){
        if(n%2 && i%W>0)pos--;
        if(!(n%2) && i%W<W-1)pos++;
      }
      assert(screen[i]==T(pos+1));
    }
  }
}

int main(){
  shift<64,64,uint32_t>();
  shift<160,120,uint16_t>();
  for(int interval:{1,30,50,67,85,100}){
    bool down=false;
    int hits=0;
    float previous=0;
    for(int t=0;t<8000;t+=interval){
      DinoSteps step(t);
      assert(step.travel>=previous && step.travel<=8);
      previous=step.travel;
      if(step.contact()&&!down)assert(step.index==hits++);
      down=step.contact();
      assert(step.swing(0)!=step.swing(1));
      for(int span:{4,8}){
        int leg=step.swing(0)?1:0;
        int plant=int(lroundf(span*step.travel))+step.foot(leg,span);
        assert(plant==(step.index+1)*span+span/2);
      }
    }
    assert(hits==8 && previous==8);
  }
  for(int ms=0;ms<8000;ms+=10){
    Canvas c;
    city::dinosaur(c,ms);
    for(int i=0;i<cityTop*64;++i)assert(c.pixels[i]==0);
  }
  puts("Dinosaur: 8 footfalls, planted feet, full-frame 1 px recoil on both panels");
}
