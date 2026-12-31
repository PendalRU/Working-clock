#include "QuadSparks.hpp"
#include <cassert>
#include <cstdio>

namespace {
using pixel::dial::Work;
using pixel::Panel;

Work sample(int clip,int index,int ms){
  Work work{};
  work.count=1;
  work.parts[0].sample(work.masks,clip,ms/50,index);
  return work;
}

int burst(int clip,int digit,int at,int slot,int part){
  constexpr int dx[]={0,9,9,0,-9,-9,0}, cy[]={22,34,58,70,58,34,46};
  const int x=pixel::dial::center[slot]+dx[part],y=cy[part];
  int visible=0;
  for(int age:{-1,0,50,79,80,100,150,159,160,200,229,230}){
    const int ms=at*50+age;
    const auto work=sample(clip,digit,ms);
    Panel p;
    quad::installationSparks(p,work,ms-15000);
    auto match=[&](int u,int v,uint32_t color){
      return Panel::pack(p.at(u,v))==Panel::pack(color);
    };
    bool found=false;
    for(int k=0;k<3;++k){
      int a=4+2*k,b=7+2*k;
      bool now=match(x+a,y-a,0xfff49e) && match(x-a,y-a,0xfff49e) &&
               match(x+b,y+a-1,0xff9337) && match(x-b,y+a-1,0xff9337);
      assert(now==(age>=0&&age<230&&age/80==k));
      found|=now;
    }
    if(!found)continue;
    work.paint(p);
    const int a=4+2*(age/80),b=7+2*(age/80);
    for(int sign:{-1,1}){
      if(x+sign*a>=16&&x+sign*a<144)visible+=match(x+sign*a,y-a,0xfff49e);
      if(x+sign*b>=16&&x+sign*b<144)visible+=match(x+sign*b,y+a-1,0xff9337);
    }
    Panel hidden;
    hidden.style.hours=hidden.style.minutes=0;
    quad::installationSparks(hidden,work,ms-15000);
    for(auto c:hidden.pixels)assert(!c);
  }
  return visible;
}
}

int main(){
  int fitted=0,shared=0;
  for(int code=0;code<25;++code){
    for(int digit=0;digit<(code>=22?1:4);++digit){
      const auto before=sample(code,digit,0);
      auto previous=before;
      for(int frame=1;frame<480;++frame){
        const auto current=sample(code,digit,frame*50);
        for(int pos=0;pos<4;++pos){
          const int added=current.masks[pos]&~previous.masks[pos];
          for(int part=0;part<7;++part)if(added&(1<<part)){
            assert(burst(code,digit,frame,pos,part)>0);
            ++fitted;
            if(code>=22)++shared;
          }
        }
        // The 0->1 and 8->9 clips exclusively remove segments.
        if(code<2||code==16||code==17){
          Panel blank;
          quad::installationSparks(blank,current,frame*50-15000);
          for(auto c:blank.pixels)assert(!c);
        }
        previous=current;
      }
    }
  }
  assert(fitted==150 && shared==14);
  std::printf("PASS: %d visible installations including %d relay fittings, 230ms sparks, no removal sparks\n",
              fitted,shared);
}
