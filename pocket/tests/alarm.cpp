#include "PocketAlarm.hpp"
#include "Touch.hpp"
#include <cassert>
#include <cstring>
#include <cstdio>
int main(){
  using A=pixel::PocketAlarm;
  pixel::Panel p;
  uint32_t last=0;
  A a;
  assert(!a.draw(p,0) && !strcmp(a.route(),"Idle") && a.pulse(300,true,50)==0);
  a.prime(false,true,1,420,420,last);
  assert(!last);
  a.prime(true,true,1,420,420,last);
  assert(!a.tick(0,true,true,1,0,420,420,0,4,last) && !a.ringing());
  for(int r=0;r<4;++r)for(int day=0;day<7;++day){
    bool expected=r<2 || (r==2 ? (day>=1&&day<=5): (day==0||day==6));
    assert(A::due(r,day)==expected);
  }
  const char* expected[]={"Speaker 1","Speaker 2","Speaker 3","Speaker 4","Idle"};
  for(unsigned speaker=0;speaker<5;++speaker){
    a={};last=0;
    a.tick(0,true,true,10,1,420,420,0,speaker,last);
    assert(a.ringing() && !strcmp(a.route(),expected[speaker]) && a.draw(p,1));
    for(unsigned t=0;t<1600;++t){
      assert(!a.pulse(t,false,15) && !a.pulse(t,true,0));
      auto sample=a.pulse(t,true,15);
      assert(sample<=10 && (speaker==4 || !sample));
    }
    if(speaker==4)assert(a.pulse(300,true,15)>0 && a.pulse(300,true,100)==64);
    assert(a.touch(301,false,true) && !a.ringing());
    assert(!a.pulse(302,true,15) && !strcmp(a.route(),"Idle") && a.draw(p,302));
    assert(!a.draw(p,6301));
    a.tick(301+A::delayMs,true,true,10,1,429,420,0,speaker,last);
    assert(a.ringing());
    auto pressed=302+A::delayMs;
    a.touch(pressed,true,false);
    a.touch(pressed+1499,true,false);
    assert(a.ringing());
    assert(a.touch(pressed+1500,true,false) && !a.ringing());
    assert(a.tick(pressed+1501,true,true,10,1,429,420,0,speaker,last));
  }
  // Existing contact must not silence the alarm. Exercise real touch debouncing.
  a={};last=0;
  a.touch(0,true,false);
  a.tick(1,true,true,9,1,420,420,1,0,last);
  a.touch(1790,true,false);
  assert(a.ringing());
  a.touch(1800,false,false);
  pixel::Touch touch;
  for(unsigned t=2000;t<2500;t+=6) {
    auto z=t<2080 || (t>2210&&t<2310) ? 800:0;
    bool twice=touch.sample(t,z,600,700);
    a.touch(t,touch.down,twice);
  }
  assert(a.phase==A::Snooze && touch.doubles==1);
  a.stop();
  assert(!a.tick(2600,true,true,9,1,420,420,1,0,last) && !a.ringing());
  assert(!a.tick(2700,true,true,10,2,420,420,1,0,last) && a.ringing());
  a.tick(2700+A::duration,true,true,10,2,425,420,1,0,last);
  assert(!a.ringing());
  uint32_t start=0xffffff00u;
  a.tick(start,true,true,11,3,420,420,0,4,last);
  assert(a.pulse(start+270,true,20)>0);
  assert(a.tick(start+A::duration,true,true,11,3,425,420,0,4,last));
  std::puts("Schedule, startup, repeats, rollover, XPT2046, stop and silent PWM calculations passed.");
}
