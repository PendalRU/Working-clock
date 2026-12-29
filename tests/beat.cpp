#include <initializer_list>
#include "Beat.hpp"
#include <cassert>
#include <cstdio>

int main(){
  using crew::Rhythm;
  static_assert(Rhythm::period*100==60000);
  for(unsigned i=0;i<800;i++){
    for(unsigned delay:{0u,30u,60u,90u}){
      auto t=i*Rhythm::period+delay;
      assert(Rhythm(t,delay).count==i);
      assert(Rhythm(t,delay).lift==0);
      assert(Rhythm(t+300,delay).lift>.999f);
      float last=0;
      for(unsigned j=0;j<=600;j+=50){
        const Rhythm pose(t+j,delay);
        assert(pose.lift>=0 && pose.lift<=1);
        assert(fabsf(pose.lift-last)<.26f);
        assert(j<=300?pose.lift>=last:pose.lift<=last);
        last=pose.lift;
      }
    }
  }
  puts("100 BPM, 800 counts, smooth motion and fixed offsets OK");
}
