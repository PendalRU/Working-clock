#include "Snowman.hpp"
#include "Weather.hpp"
#include <cassert>
#include <cstdio>
#include <cstring>

using namespace crew;

static void noSnowman(const View& v,uint32_t ms){
  Canvas original;
  original.draw(v);
  auto after=original;
  drawSnowman(after,v,ms);
  assert(!std::memcmp(original.pixels,after.pixels,sizeof(original.pixels)));
}

static void snow(){
  for(bool lively:{false,true})for(int minute:{22,23}){
    View v;
    v.lively=lively;
    v.live=v.before=v.after={18,minute,0,1,1,2};
    v.moon=.65f;
    int center=minute%2?32:31,side=minute%2?-1:1;
    int steps=0;
    for(int ms=0;ms<60000;ms+=50){
      v.live.second=ms/1000;
      v.townMs=ms;
      Canvas base;base.draw(v);
      auto c=base;
      drawSnowman(c,v,ms);
      auto wet=c;
      drawWeather(wet,Weather::Snow,ms);
      bool changed=false;
      for(int i=0;i<4096;++i){
        if(c.pixels[i])assert(c.pixels[i]==wet.pixels[i]);
        if(c.pixels[i]==base.pixels[i])continue;
        changed=true;
        assert(i/64>=cityTop && i/64<=floorY && ms>=5000 && ms<48500);
      }
      if(changed)++steps;
      auto at=[&](int x,int y){return c.pixels[64*y+center+side*x];};
      if(ms==7900)assert(at(0,floorY-3)==winter::Stage::snow);
      if(ms==11200)assert(at(-2,floorY-8)==0xff9324);
      if(ms==11500)assert(at(-2,floorY-9)==0xff9324);
      if(ms>=15500 && ms<45900){
        assert(at(-3,floorY-9)==winter::Stage::carrot);
        assert(at(0,floorY-6)==winter::Stage::wool);
        assert(at(0,floorY-4)==winter::Stage::coal);
        assert(at(0,floorY-2)==winter::Stage::coal);
        assert(at(0,floorY-12)==0x1bacd3);
      }
      if(ms==12500 || ms==22600){
        v.phase=ms/10;
        noSnowman(v,ms);
        v.phase=-1;
      }
    }
    assert(steps>830);
  }
  puts("Snowman rolls in from both sides, gets a carrot adjustment, stands and melts clear of the crew");
}

static void rain(){
  for(bool lively:{false,true})for(int minute:{59,39,37,30,31,26}){
    int canopies=0;
    for(int t=0;t<end;t+=50){
      View v;
      v.phase=t;
      v.lively=lively;
      v.before={20,minute,59,23,2,4};
      v.after={20+(minute==59),(minute+1)%60,0,23,2,4};
      v.live=t<turn?v.before:v.after;
      noSnowman(v,t);
      Canvas dry,wet;
      dry.draw(v);
      v.rainGear=true;
      wet.draw(v);
      Canvas reflections;
      reflections.pavement(v,v.horizon.sun.altitude);
      for(int i=0;i<4096;++i){
        Ink a=dry.pixels[i],b=wet.pixels[i];
        if(a==b)continue;
        if(i/64==floorY+2){
          assert(b==reflections.pixels[i] && i%64!=v.live.second+2);
          continue;
        }
        bool hat=false;
        for(const auto& palette:hats)hat|=a==palette.crown || a==palette.shell;
        assert((i/64>=floorY-14 && i/64<=floorY-10) || (hat && (b==0xfff3dd || b==0xed4655)));
        for(Ink color:{v.hour,v.minute})
          assert(a!=color && a!=Canvas::bevel(color,30) && a!=Canvas::bevel(color,-30));
        assert(a!=0xfff2d3 && a!=0xffecd4 && a!=0x5b7c97 && a!=0x88a5b4);
        if(b==0x22e7dd || b==0xff5564)++canopies;
      }
    }
    assert(canopies>50);
  }
  puts("Rain hats preserve all bar faces, hands, rails and the skyline outside the canopy");
}

int main(){
  snow();
  rain();
}
