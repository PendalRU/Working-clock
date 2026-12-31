#include "QuadFace.hpp"
#include <cassert>
#include <cstdio>

namespace c=crew::city;
namespace e=crew::events;
using pixel::Panel;

static Panel p;
static quad::Face face;
static quad::Inputs i;
static crew::View v;
static uint32_t dot(int x,int y){return face.at(p,x,y);}
static void render(){
  c::life.update(i.now);
  e::director.update(i.now,false);
  face.render(p,v,i);
}
static void quiet(){
  face.reset();
  c::life={};e::director={};
  i={};v={};
  i.traffic=i.rare=false;
  i.now=22500;i.t=22500;i.minute=29870000;
  v.live={20,59,22,30,12,3};
  v.outsideTemp=14;v.horizon.sun.altitude=-12;
}

static void rgb(){
  static_assert(sizeof(p.pixels[0])==4);
  static_assert(Panel::pack(0x123457)==0x123457);
  static_assert(Panel::expand(0x07e0)==0x00ff00);
  quiet();
  // All 256 shades survive blending and the additional eight rows.
  for(int n=0;n<256;++n)p.dot(16+(n%128),6+n/128,n*0x010101u);
  face.calendar(p,v,true,nullptr,0);
  for(int n=0;n<256;++n)assert(dot(n%128,14+n/128)==n*0x010101u);
  p.box(0,0,20,20,0x010305);
  pixel::visits::stamp(p,pixel::sprites::birds[0],0,0);
  assert(p.at(0,0)==0x010305); // transparent pixel
  assert(p.at(7,3)==Panel::expand(pixel::sprites::colors[1]));
  pixel::street::stamp(p,0,0,0);
  assert(p.at(0,0)==Panel::expand(pixel::extra_art::ink[1]));
}

static void dial(){
  quiet();
  // The original geometry is preserved even across the two panel seams.
  constexpr int dx[]={0,9,9,0,-9,-9,0};
  constexpr int y[]={30,42,66,78,66,42,54};
  for(int m=0;m<1440;++m){
    v.live.hour=m/60;v.live.minute=m%60;
    render();
    const auto expected=scene::format(v.live.hour,v.live.minute);
    for(int digit=0;digit<4;++digit){
      for(int bar=0;bar<7;++bar){
        const auto color=dot(pixel::dial::center[digit]-16+dx[bar],y[bar]);
        assert((((color>>8)&255)>170)==bool(expected.digits[digit]&(1<<bar)));
      }
    }
  }
  for(int s=0;s<60;++s){
    i.t=1000*s+350;
    i.animate=false;
    render();
    for(int x=0;x<128;++x){
      const bool current=x>=4+s*2 && x<6+s*2;
      assert((Panel::pack(dot(x,126))==Panel::pack(0xff901f))==current);
    }
    v.showSeconds=false;
    render();
    for(int x=0;x<128;++x)assert(Panel::pack(dot(x,126))!=Panel::pack(0xff901f));
    v.showSeconds=true;
  }
  // The DST boundary must not start a fictitious 01:59 -> 02:00 job.
  v.live={1,59,59,29,3,0};i.neighbour={3,0};i.t=59000;
  i.animate=true;render();
  Panel old=p;
  i.t=19000;render();
  for(int y=19;y<116;++y)for(int x=16;x<144;++x)
    if(x<78||x>81)assert(p.at(x,y)==old.at(x,y));
}

static void calendar(){
  quiet();
  v.outsideTemp=-14;
  render();
  assert(dot(0,6)>>16>200); // sign
  for(int y=0;y<14;++y)for(int x:{34,35,70,71,72,73,126,127})
    assert((dot(x,y)&255)<90);
  const Panel base=p;
  for(const char *origin:{"DUBLIN","SAN FRANCISCO","FRANKFURT AM MAIN WEST"}){
    const auto start=i.now;
    c::life.pass(start,135,"PARIS",3,origin);
    assert(c::life.flying);
    for(int age:{500,7000,12500}){
      i.now=start+age;
      render();
      const int keep=pixel::visits::cityWidth(origin)<=56?72:36;
      int letters=0;
      for(int y=0;y<14;++y)for(int x=0;x<128;++x){
        if(x<keep)assert(dot(x,y)==base.at(x+16,y));
        else if(y>=7&&(dot(x,y)>>16)>180)++letters;
      }
      assert(letters>25);
    }
    i.now=start+14000;render();
    assert(!c::life.flying);
    for(int y=0;y<14;++y)for(int x=0;x<128;++x)
      assert(dot(x,y)==base.at(x+16,y));
  }
}

static void fullWeather(){
  quiet();
  i.clouds=false;
  i.wind=11;i.bearing=90;
  // The square's eight extra rows must continue the sky, not a repeated
  // pixel. Check the two joins before testing falling particles.
  for(int y=0;y<14;++y)p.box(16,y,128,1,1+y);
  for(int y=0;y<8;++y)std::fill_n(face.sky+128*y,128,50+y);
  face.calendar(p,v,true,nullptr,0);
  for(int y=0;y<22;++y)assert(dot(35,y)==unsigned(y<8?50+y:1+y-8));
  for(auto from:{"DUBLIN","SAN FRANCISCO"}){
    std::fill_n(face.sky+128*6,128,0x76cdfc);
    face.calendar(p,v,true,from,7000);
    for(int x=72;x<128;++x)assert(dot(x,6)==0x76cdfc);
  }
  Panel text{};
  quad::Face letters;
  letters.calendar(text,v,true,nullptr,0);
  for(auto condition:{crew::Weather::Rain,crew::Weather::Snow,crew::Weather::Sleet}){
    bool rows[128]{},zones[3]{};
    for(unsigned t=0;t<12000;t+=73){
      i.now=330000+t;i.weather=crew::Weather::Clear;
      render();
      const auto dryFace=face;
      const auto dry=p;
      i.weather=condition;
      render();
      for(int y=0;y<128;++y)for(int x=0;x<128;++x){
        const bool changed=dot(x,y)!=dryFace.at(dry,x,y);
        if((y<14&&letters.at(text,x,y))||(y>=124&&(x==48||x==49)))assert(!changed);
        if(changed)rows[y]=true;
        if(changed&&y<14)zones[x<36?0:x<72?1:2]=true;
      }
    }
    for(bool seen:rows)assert(seen);
    for(bool seen:zones)assert(seen);
  }
}

static void animations(){
  quiet();
  for(int k=1;k<=c::Birds;++k){
    if(k==c::AlarmInfo||k==c::Conditions)continue;
    c::life.test(k,i.now);
    const auto start=i.now;
    while(c::life.preview!=c::Live){
      render();
      if(k==c::Rex&&i.now-start==1650)assert(face.shakeY==-1);
      i.now+=50;
    }
    assert(!face.shakeX&&!face.shakeY);
  }
  for(int k=1;k<=e::BarOut;++k){
    e::director.test(k,i.now);
    bool dropped=false;
    while(e::director.preview!=e::Live){
      v.demo=k>=e::Wind||e::director.jobPreview(e::Preview(k));
      render();
      if(k>=e::BarIn)for(int y=90;y<97;++y)for(int x=16;x<144;++x)
        if(p.pixels[160*y+x]==Panel::pack(0xffe858))dropped=true;
      i.now+=50;
    }
    if(k>=e::BarIn)assert(dropped);
    v.demo=false;
  }
  for(int k=0;k<8;++k){
    i.weather=crew::Weather(k);
    i.wind=40;i.cover=75;i.bearing=90;
    render();
  }
  quiet();
  i.dancing=true;
  for(int k=0;k<100;++k){render();i.now+=50;}
  assert(face.active()&&face.party.full());
  i.dancing=false;
  for(int k=0;k<100;++k){render();i.now+=50;}
  assert(!face.active());
  e::director.report.receive(2,70,i.now);
  render();
  assert(face.cues.vehicleOn&&face.cues.progress==70&&face.cues.down==2);
  i.now+=100000;render();
  assert(!face.cues.vehicleOn);
}

static void nyanCat(){
  quiet();
  // Both layers of the visitor pass behind the current clock. Rare
  // visitors may be disabled during a manual preview.
  constexpr uint32_t start=0u-5000u;
  i.clouds=false;
  i.now=start+4000u;
  render();
  Panel expected{};
  face.backdrop(expected,v,i,c::Live,e::Nyan,4000,i.t);
  pixel::nyan::trail(expected,4000,false);
  pixel::nyan::paint(expected,4000,false);
  pixel::dial::colon(expected,i.t/1000,i.t%1000);
  pixel::dial::Work work;
  int minute=v.live.hour*60+v.live.minute;
  work.plan(minute,minute,0,0);
  pixel::dial::digits(expected,work.masks);
  Panel inFront=expected;
  pixel::nyan::paint(inFront,4000,false);
  int changed=0,covered=0;
  for(int y=14;y<116;y++)for(int x=16;x<144;x++){
    changed+=p.at(x,y)!=expected.at(x,y);
    covered+=inFront.at(x,y)!=expected.at(x,y);
  }
  assert(changed>100&&covered>0);
  e::director.test(e::Nyan,start);
  render();
  assert(e::director.preview==e::Nyan&&!face.active()&&!face.cues.act);
  for(int y=14;y<116;y++)for(int x=16;x<144;x++)assert(p.at(x,y)==expected.at(x,y));
  i.now=start+9999u;render();
  assert(e::director.preview==e::Nyan);
  i.now=start+10000u;render();
  assert(e::director.preview==e::Live);
}

static void giants(){
  quiet();
  constexpr uint32_t start=0u-10000u;
  i.clouds=false;
  i.now=start+13200u;
  render();
  const Panel clock=p;
  e::director.test(e::Giants,start);
  assert(!e::director.jobPreview(e::Giants));
  for(unsigned age:{0u,13200u,20559u}){
    i.now=start+age;
    render();
    assert(e::director.preview==e::Giants&&!v.demo&&!face.active()&&!face.cues.act);
    if(age==13200u){
      int changed=0;
      for(int y=14;y<116;y++)for(int x=16;x<144;x++)
        changed+=clock.at(x,y)!=p.at(x,y);
      assert(changed>100);
    }
  }
  i.now=start+20560u;
  render();
  assert(e::director.preview==e::Live&&!face.shakeX&&!face.shakeY);
  quad::Face reference;
  Panel normal;
  reference.render(normal,v,i);
  for(int y=0;y<128;y++)for(int x=0;x<128;x++)assert(dot(x,y)==reference.at(normal,x,y));
  e::director.test(e::Giants,i.now);
  e::director.update(i.now+1,true);
  assert(e::director.preview==e::Live);
}

static void coffee(){
  for(bool preview:{false,true}){
    quiet();
    i.rare=true;
    constexpr int minute=29977792;
    uint32_t base=0u-32600u;
    if(preview)e::director.test(e::Coffee,base+34000);
    bool atWork=false;
    for(int t=preview?34000:12000;t<74000;t+=50){
      i.now=base+t;i.t=t%60000;i.minute=minute+t/60000;
      v.live={16,int(i.minute%60),i.t/1000,30,12,3};
      render();
      assert(!face.active()); // a break must not publish the Dance status
      if(t>=39000&&t<42000)assert(face.party.onBreak()&&face.party.full());
      if(t==42000)assert(face.party.assigned);
      for(auto &s:face.party.seats)atWork|=s.busy;
    }
    assert(atWork&&!face.party.active()&&e::director.preview==e::Live);
  }
}

int main(){
  rgb();dial();calendar();fullWeather();animations();coffee();nyanCat();giants();
  puts("Quad face: RGB888, palettes, 1440 times, 60 stones, DST, routes, previews, music, service vehicles OK");
}
