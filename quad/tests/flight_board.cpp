// Real renderer on the host. Never sends a flight onto an installed clock.
#include "QuadFace.hpp"
#include <cassert>
#include <cstdio>
#include <array>

namespace {
using namespace quad;
pixel::Panel p;
Face face;
crew::View v;
Inputs i;
namespace c=crew::city;
uint32_t at(int x,int y){return face.at(p,x,y);}
constexpr uint32_t launch=0u-4800u;
void render(int age){
  i.now=launch+age;
  c::life.update(i.now);
  face.render(p,v,i);
}
void setup(){
  c::life={};crew::events::director={};face={};v={};i={};
  i.minute=29870000;i.t=22200;i.clouds=i.traffic=i.rare=false;
  v.live={18,36,22,1,1,5};v.outsideTemp=9;v.horizon.sun.altitude=30; // Static sky, no twinkling.
}
void sample(const char* from,int progress,int altitude=10668,int speed=826){
  setup();
  air::receive(launch,124,"PARIS",3,from,{altitude,speed,progress});
}
using Title=std::array<uint32_t,128*27>;
Title title(){
  Title capture{};
  for(int y=0;y<27;++y)for(int x=0;x<128;++x)capture[y*128+x]=at(x,y);
  return capture;
}
void test(){
  setup();
  render(0);
  const auto base=title();
  std::array<uint32_t,128*101> body{};
  for(int y=27;y<128;++y)for(int x=0;x<128;++x)body[(y-27)*128+x]=at(x,y);
  for(int pct:{0,1,25,53,99,100}){
    sample("DUBLIN",pct);
    render(-500);
    assert(c::life.flying&&base==title());
    render(0);
    assert(base==title());
    render(7000);
    auto flight=title();
    assert(flight!=base);
    // Verify there is no calendar ink or metadata text left over.
    v.outsideTemp=-21;v.live.dow=2;v.live.day=17;v.live.month=9;
    render(7000);assert(title()==flight);
    const int marker=8+(111*pct+50)/100;
    for(int x=0;x<128;++x){
      assert((at(x,20)==0xfff6d2)==(abs(x-marker)<=6));
      for(int y:{25,26})assert(at(x,y)==base[y*128+x]);
    }
    // Airborne heading and destination stay independent of the strip.
    for(int y=27;y<36;++y)for(int x=0;x<128;++x)
      assert(at(x,y)==body[(y-27)*128+x]);
    air::receive(launch+8000,200,"ROME",0,"MUNICH",{20,188,77});
    assert(air::report.percent==pct&&c::life.flightAt==launch);
    v.live.day=1;v.live.month=1;v.live.dow=5;v.outsideTemp=9;
    render(13000);
    assert(title()==flight);
    render(14000);
    assert(!c::life.flying&&base==title());
  }
  sample("FRANKFURT AM MAIN WEST",26,18288,1296);
  render(1000);
  auto start=title();
  render(12800);
  assert(title()!=start);
  for(int y=0;y<25;++y)for(int x=0;x<70;++x)assert(at(x,y)==start[y*128+x]);
  sample("",0,0,111);render(7000);assert(at(8,20)==0xfff6d2);
  sample("DUBLIN",101);render(7000);assert(!air::report.valid());
  sample("DUBLIN",65);render(14000);assert(!c::life.flying);
  air::receive(launch,125,"PARIS",3,"DUBLIN");render(7000);
  assert(!air::report.valid()&&c::life.flying&&at(0,7)==base[7*128]);
  sample("DUBLIN",53);i.flights=false;render(7000);assert(!c::life.flying&&base==title());
}
}
int main(){
  test();
  puts("Quad flight data: deferred takeoff, 14s, 32-bit wrap, fixed progress, title restore, long and missing names OK");
}
