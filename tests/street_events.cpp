#include "StreetEvents.hpp"
#include <cassert>
#include <climits>
#include <cstdio>
#include <cstring>

using namespace crew;
using namespace crew::events;

static Canvas render(Street scene,int age,int percent=0){
  Canvas c;
  for(auto& color:c.pixels)color=0x123456;
  for(int y=11;y<cityTop;++y)for(int x=0;x<64;++x)c.pixels[y*64+x]=0;
  drawStreet(c,scene,age,percent);
  return c;
}

static bool equal(const Canvas& a,const Canvas& b){
  return !memcmp(a.pixels,b.pixels,sizeof(a.pixels));
}

static int count(const Canvas& c,Ink color){
  int n=0;
  for(auto v:c.pixels)n+=v==color;
  return n;
}

int main(){
  const Canvas clear=render(Street::None,0);
  static_assert(length(Street::None)==0);
  assert(equal(clear,render(Street(255),0)));
  for(auto scene:{Street::Tool,Street::Boss,Street::Rescue,Street::Truck,Street::Robot,Street::Balloon}){
    const int span=length(scene);
    assert(span>0 && (scene==Street::Boss?span==31000:span<=10000));
    for(int t:{INT_MIN,-1,0,span-1,span,span+1,INT_MAX})
      assert(equal(clear,render(scene,t,100)));
    int active=0,first=span,last=0;
    for(int t=0;t<span;t+=10){
      Canvas frame=render(scene,t,t*100/span);
      bool visible=false;
      for(int k=0;k<4096;++k)if(frame.pixels[k]!=clear.pixels[k]){
        assert(frame.pixels[k] && frame.pixels[k]<=0xffffff);
        if(scene==Street::Balloon)assert(k/64>=11 && k/64<cityTop);
        else assert(k/64>=cityTop && k/64<=floorY);
        visible=true;
      }
      if(visible){++active;if(first==span)first=t;last=t;}
    }
    assert(active*10>=span*7/8);
    assert(active==(last-first)/10+1);
    Canvas midpoint=render(scene,span/2,50);
    assert(equal(midpoint,render(scene,span/2,50)));
  }
  // Exactly one spanner exists throughout the fall, recovery and handoff.
  for(int t=1100;t<5500;t+=10)assert(count(render(Street::Tool,t),0xf4ffff)==1);
  auto forkRow=[](int t){
    auto c=render(Street::Tool,t);
    for(int i=0;i<4096;++i)if(c.pixels[i]==0xf4ffff)return i/64;
    return -1;
  };
  assert(forkRow(1880)<forkRow(2290) && forkRow(2290)>forkRow(2430));
  assert(forkRow(3000)>forkRow(3860) && forkRow(3860)>forkRow(4280));
  for(int t=2700;t<3900;t+=30){
    Canvas c;
    for(unsigned i=0;i<4096;++i)c.pixels[i]=0x1000000+i;
    drawStreet(c,Street::Tool,t);
    for(unsigned i=0;i<4096;++i)
      assert(c.pixels[i]<=0xffffff || c.pixels[i]==0x1000000+i);
  }
  // The foreman is already watching before any workers cross the scene.
  for(int t=2000;t<23000;t+=50){
    auto visit=render(Street::Boss,t);
    assert(count(visit,0xffffff)==3 && count(visit,0x874631)==0);
    assert(count(visit,0x058c4d)==0);
    if(t>=3050 && t<22400)assert(visit.pixels[(floorY-14)*64+31]==0xffffff);
  }
  assert(count(render(Street::Boss,23840),0x874631)>10);
  assert(!count(render(Street::Boss,25000),0x058c4d));
  for(int i=0;i<5;++i)assert(count(render(Street::Boss,25200+i*145),0x058c4d)==i+1);
  assert(count(render(Street::Boss,27700),0x058c4d)==5);
  assert(!count(render(Street::Boss,28700),0x874631));
  assert(!equal(render(Street::Rescue,2300),render(Street::Rescue,2860)));
  Canvas parked=clear,flashing=clear;
  drawVan(parked,2000,1755400u);
  drawVan(flashing,2000,1755950u);
  assert(!equal(parked,flashing));
  for(int t=0;t<=2000;t+=20){
    Canvas together=clear;
    drawVan(together,t,UINT32_MAX-t);
    drawTruck(together,length(Street::Truck)-t,78);
    Canvas reversed=clear;
    drawTruck(reversed,length(Street::Truck)-t,78);
    drawVan(reversed,t,UINT32_MAX-t);
    assert(equal(together,reversed));
    for(int y=cityTop;y<=floorY;++y)for(int x=35;x<39;++x)
      assert(together.pixels[64*y+x]==clear.pixels[64*y+x]);
  }
  // The load is a direct function of measured progress. An early restart
  // must be able to show a smaller load without waiting for the next truck.
  int last=-1;
  for(int pct=0;pct<=100;++pct){
    auto frame=render(Street::Truck,4000,pct);
    assert(count(frame,0xfffad8)==pct/10);
    assert(count(frame,0x76ffc0)==pct/5);
    int boxes=0;
    for(int y=floorY-12;y<=floorY-4;++y)
      for(int x=1;x<26;++x)boxes+=frame.pixels[y*64+x]!=0x123456;
    assert(boxes>=last);
    last=boxes;
  }
  assert(last==180);
  assert(equal(render(Street::Truck,3500,INT_MIN),render(Street::Truck,3500,0)));
  assert(equal(render(Street::Truck,3500,INT_MAX),render(Street::Truck,3500,100)));
  // All four digits lit. At every instant, each balloon stroke must
  // disappear behind the original foreground, including fractional edges.
  View face;
  face.live=face.before=face.after={8,38,12,30,12,3};
  Canvas clock;
  clock.draw(face);
  int occluded=0,visible=0;
  for(int t=0;t<length(Street::Balloon);t+=25){
    Canvas air,layered=clock;
    drawStreet(air,Street::Balloon,t);
    drawStreet(layered,Street::Balloon,t);
    for(int k=0;k<4096;++k){
      Ink pixel=clock.pixels[k];
      assert(layered.pixels[k]==(pixel?pixel:air.pixels[k]));
      if(air.pixels[k]){
        if(pixel)++occluded;
        else ++visible;
      }
    }
  }
  assert(occluded>3000 && visible>12000);
  puts("Behind-digit balloon, full-shift supervision, helper, simultaneous vehicles, beacon and 101 loads OK");
}
