#include "CityLife.hpp"
#include "Glance.hpp"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <algorithm>
#include <cstdlib>

using namespace crew;
using namespace crew::city;
int main(){
  setenv("TZ","Europe/Berlin",1);tzset();
  auto stamp=[](int mo,int day,int hr,int min,int dst=-1){
    tm t{};t.tm_year=126;t.tm_mon=mo-1;t.tm_mday=day;t.tm_hour=hr;t.tm_min=min;t.tm_isdst=dst;
    return mktime(&t);
  };
  using glance::next;
  // Friday evening to Monday. Missing and repeated wall hours in Germany.
  assert(next(stamp(1,2,23,59),420,2,0)==2*1440+421);
  assert(next(stamp(1,2,23,59),420,3,0)==421);
  assert(next(stamp(3,29,1,30),210,1,0)==60);
  assert(next(stamp(3,29,1,30),150,1,0)==1440);
  assert(next(stamp(10,25,2,5,1),150,1,0)==25);
  assert(next(stamp(10,25,2,45,1),150,1,0)==45);
  uint32_t last=(((2026-2024)*13+10)*32+25)*1440+151;
  assert(next(stamp(10,25,2,45,1),150,1,last)==1440+45);
  assert(!Horizon::at(0,NAN,NAN).valid);
  auto summer=Horizon::at(stamp(6,21,13,0),52,15);
  auto winter=Horizon::at(stamp(12,21,12,0),52,15);
  assert(std::abs(summer.sun.altitude-61.44)<.3&&std::abs(winter.sun.altitude-14.56)<.3);
  assert(Horizon::at(stamp(6,21,6,0),52,15).sun.azimuth<90);
  assert(Horizon::at(stamp(6,21,20,0),52,15).sun.azimuth>270);
  // August 12 eclipse and March 3 full moon. Three pixels easily resolve a 5° error.
  auto eclipse=Horizon::at(stamp(8,12,19,45),52,15);
  assert(fabsf(eclipse.sun.altitude-eclipse.moon.altitude)<3);
  auto full=Horizon::at(stamp(3,3,0,45),52,15);
  assert(full.moon.altitude>38 && full.sun.altitude<-38);
  View v;v.before=v.after=v.live={22,38,12,29,12,2};v.moon=.65f;v.outsideTemp=-12;
  Canvas mask,frame;
  mask.draw(v);
  static_assert(Saucer==4 && Conditions==12 && Birds==13 && Plane>Birds);
  static_assert(!validPaint(-1) && validPaint(15) && !validPaint(16));
  assert(length(Plane)==14000);
  for(int paint=0;paint<16;++paint)for(bool leftward:{false,true}){
    for(int i=0;i<paint;++i)assert(liveries[i].tail!=liveries[paint].tail);
    Canvas still=mask;
    Frame{}.skyBackdrop(still,summer,nullptr,Weather::Clear,v.moon);
    int left=0,right=0;
    for(int age=0;age<length(Plane);age+=50){
      frame=mask;
      Frame{Plane,age,leftward,true,2,Destination("PARIS"),paint,Destination("DUBLIN")}.skyBackdrop(frame,summer,nullptr,Weather::Clear,v.moon);
      for(int k=digitTop*64;k<4096;++k)if(frame.pixels[k]!=still.pixels[k]){
        assert(k/64>=offY[scene::A]-1 && k/64<cityTop);
        assert(!mask.pixels[k]);
        if(k%64<32)++left;else ++right;
      }
    }
    assert(left>300 && right>300);
  }
  puts("Level flights behind the digits in both directions, 16 paint schemes OK");
  {
    for(Frame skipped:{Frame{Plane,3000,false,true},Frame{Plane,3000,true,false,2,Destination("ROME")},
                       Frame{Plane,3000,false,true,2,Destination("PARIS"),16}}){
      frame=mask;
      skipped.skyBackdrop(frame,{},nullptr,Weather::Clear);
      assert(!skipped.flight() && !memcmp(frame.pixels,mask.pixels,sizeof(mask.pixels)));
    }
    Life air;
    char name[]="NEW YORK";
    char from[]="DUBLIN";
    air.pass(1000,90,name,11,from);
    name[0]=from[0]='X';
    air.pass(2000,270,"PARIS",4);
    auto blank=air.schedule(2000,42,2000,true,false,false,true,false,false);
    assert(blank.scene==Live && air.skyFrame(2000,blank).age==1000);
    auto labelled=air.skyFrame(6000,air.schedule(6000,42,6000,true,false,false,true,false,false));
    assert(labelled.flight() && labelled.paintIndex==11 && !labelled.reverse && labelled.age==5000);
    assert(!strcmp(labelled.origin.name,"DUBLIN"));
    assert(!strcmp(labelled.destination.name,"NEW YORK"));
    labelled.age=3200;
    frame=mask;
    labelled.skyBackdrop(frame,summer,nullptr,Weather::Clear,v.moon);
    int white=0;
    for(int k=0;k<digitTop*64;++k){
      if(k%64<17)assert(mask.pixels[k]==frame.pixels[k]);
      else if(frame.pixels[k]==0xffffff)++white;
    }
    assert(white>35);
    air.update(14999);assert(air.flying);
    air.update(15000);assert(!air.flying);
    air.pass(15001,270,nullptr,0);
    air.pass(15001,270,"ROME",-1);
    air.pass(15001,270,"ROME",16);
    for(auto invalid:{"","A","  ","--"," -A","B-","ABCDEFGHIJKLMNOPQRSTUVWXY","A*B","PARIS\n"}){
      air.pass(15001,270,invalid,3);
      assert(!air.flying);
    }
    assert(air.schedule(15000,42,15000,true,false,false,true,false,false).scene==Live);
    air.test(Plane,16000);
    assert(air.schedule(17000,42,17000,true,false,false,true,false,false).scene==Live);
    air.pass(18000,270,"ROME",9,"!INVALID");
    assert(air.flying && !air.origin.name[0] && air.leftward);
    assert(air.schedule(18500,42,18500,true,false,false,false,false,false).scene==Live);
    assert(!air.flying);
  }
  for(int j=Taxi;j<=Birds;++j){
    if(j==AlarmInfo||j==Conditions)continue;
    int behind=0;
    for(int age=0;age<length(Scene(j));age+=50){
      View face=v;face.horizon=age%100==0?summer:winter;face.trees=true;
      Frame sample{Scene(j),age,age%100==0};
      sample.prepare(face);
      frame.draw(face);
      // Discs are behind visitors. Only the time, header and street are
      // foreground occluders. Use identical lighting for the neutral frame.
      assert(std::equal(mask.pixels,mask.pixels+cityTop*64,frame.pixels));
      Canvas baseline=frame;
      Frame{}.skyBackdrop(baseline,face.horizon,nullptr,Weather::Clear,face.moon);
      sample.paint(frame);
      sample.skyBackdrop(frame,face.horizon,nullptr,Weather::Clear,face.moon);
      for(int k=0;k<4096;k++){
        int row=k/64;
        if(row>=cityTop && row<=floorY)continue;
        if(row<cityTop && (row<digitTop || mask.pixels[k]))assert(baseline.pixels[k]==mask.pixels[k]);
        if(row>=11 && row<cityTop && !mask.pixels[k] && (j==Saucer||j==Birds))
          behind+=frame.pixels[k]!=baseline.pixels[k];
        else assert(frame.pixels[k]==baseline.pixels[k]);
      }
    }
    if(j==Saucer||j==Birds)assert(behind>300);
  }
  Life s;int count[Plane+1]{},lanes[3]{};
  for(unsigned minute=0;minute<1440;++minute){
    Scene previous=Live;
    for(int t=0;t<60000;t+=50){
      auto slot=s.schedule(minute*60000+t,minute,t,true,true,true,true,false,false);
      if(slot.scene==Live)continue;
      assert(t>=end-turn&&t<arrive);
      assert(!slot.actual&&slot.age>=0&&slot.age<length(slot.scene));
      if(previous==Live){
        ++count[slot.scene];
        if(slot.scene==Birds)++lanes[slot.lane];
      }
      else assert(previous==slot.scene);
      previous=slot.scene;
      for(bool snow:{true,false})assert(s.schedule(t,minute,t,true,true,true,true,!snow,snow).scene==Live);
    }
  }
  assert(count[Plane]==0&&count[Saucer]==6&&count[Rex]==6&&count[Birds]>250);
  for(int i=1;i<=3;++i)assert(count[i]>130&&lanes[i-1]>40);
  s.test(Birds,15000);
  assert(s.schedule(17900,5,22000,true,false,false,0,true,true).scene==Birds);
  s.update(23000);assert(s.preview==Live);
  for(int m=0;m<90;++m)for(int t=0;t<60000;t+=100)
    assert(s.schedule(23000+m*60000+t,m,t,true,false,false,0,false,false).scene==Live);
  for(int t=0;t<60000;t+=100){
    Life a;a.pass(t,90,"PARIS",7,"DUBLIN");
    int seen=0;
    for(int now=t;now<t+15000;now+=100){
      auto road=a.schedule(now,now/60000u,now%60000,true,true,true,true,false,t%300==0,t%700==0);
      auto f=a.skyFrame(now,road);
      if(f.scene==Plane){
        assert(f.flight()&&!f.reverse&&f.paintIndex==7&&f.age==now-t);
        ++seen;
      }else assert(now-t>=14000);
    }
    assert(seen==140);
  }
  s.pass(0,-1,"PARIS",0);assert(!s.flying);
  s.pass(1,30,"PARIS",2);s.update(45000);assert(!s.flying);
  const uint32_t start=UINT32_MAX-200;
  s.pass(start,180,"MADRID",3);
  s.update(start+13999);assert(s.flying && s.skyFrame(start+13999,{}).age==13999);
  s.update(start+14000);assert(!s.flying);
  for(int seconds=5;seconds<=60;++seconds){
    s.test(Conditions,start,seconds);
    uint32_t air=start+seconds*1000u;
    assert(s.showingWeather(start)&&s.showingWeather(air-1));
    s.update(air);assert(s.preview==Conditions&&!s.showingWeather(air));
    s.update(air+5999);assert(s.preview==Conditions);
    s.update(air+6000);assert(s.preview==Live);
  }
  for(float bad:{NAN,0.f,4.f,61.f,INFINITY}){
    s.test(Conditions,start,bad);assert(s.weatherMs==15000);
  }
  s.test(Conditions,0,5);assert(!s.showingWeather(5000));
  s.test(Conditions,5100);assert(s.showingWeather(5100)&&s.weatherMs==15000);
  s.test(Live,5200);assert(!s.showingWeather(5200));
  s.test(Birds,5300,60);s.update(13300);assert(s.preview==Live);
  glance::Sample a;
  a.set(850,UINT32_MAX-25);
  assert(a.get(300,true,1,600000)==850&&a.get(300,false,1,600000)==-1);
  assert(a.get(600001,true,1,600000)==-1);
  for(auto condition:{"snowy","sunny","clear-night","rainy","cloudy","unknown","partlycloudy","fog"})
    for(int t=0;t<6000;t+=50)glance::outside(frame,t,condition,t%125-32,42.f);
  glance::outside(frame,0,"unknown",NAN,NAN);
  for(int repeat=0;repeat<4;repeat++)glance::alarm(frame,50,stamp(1,2,5,5),420,repeat,0,true,-1);
  puts("Living city: 1440 minutes, live pass scheduling, rooftop masks, seasonal sun, moon, gestures and DST OK");
}
