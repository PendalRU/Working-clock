#include "Perch.hpp"
#include <cassert>
#include <cstdio>

using namespace crew;
using namespace crew::city;

static View face(int hour,int minute){
  View v;
  v.live=v.before=v.after={hour,minute,30,29,12,2};
  v.outsideTemp=-12;
  return v;
}

// Check each available perch against the actual segment masks, including
// 11:11, disabled colours, zeros without a middle and fours without a top.
static void sockets(){
  int species=0;
  for(int m=0;m<1440;++m)for(int lights=0;lights<4;++lights){
    auto v=face(m/60,m%60);
    if(!(lights&1))v.hour=0;
    if(!(lights&2))v.minute=0;
    const auto digits=scene::format(m/60,m%60);
    unsigned available=0,seen=0;
    for(int d=0;d<4;++d)if(d<2?v.hour:v.minute)
      for(int bar:{scene::A,scene::G,scene::D})
        if((d!=0 || bar!=scene::A) && (digits.digits[d]&(1<<bar)))available|=1u<<(7*d+bar);
    for(unsigned seed=0;seed<12;++seed){
      Visit b;
      assert(b.land(v,0,seed+256*(m%3),false)==bool(available));
      if(!available){assert(!b.active);continue;}
      assert(b.active && b.species>=0 && b.species<3);
      assert(b.digit>=0 && b.digit<4 && b.bar>=0 && b.bar<7);
      assert(b.digit!=0 || b.bar!=scene::A);
      assert(digits.digits[b.digit]!=scene::masks[1]);
      species|=1<<b.species;
      seen|=1u<<(7*b.digit+b.bar);
    }
    assert(seen==available);
  }
  assert(species==7);
  // All eleven allowed positions must still be reachable during real visits.
  auto v=face(22,28);
  Canvas c;
  unsigned seen=0;
  bool flock=false;
  for(unsigned minute=0;minute<256;++minute){
    Perch birds;
    Frame f{Birds,0};
    birds.draw(c,v,f,0,minute,true,false);
    if(birds.live.active)seen|=1u<<(7*birds.live.digit+birds.live.bar);
    else flock|=f.scene==Birds;
  }
  unsigned expected=0;
  for(int d=0;d<4;++d)for(int bar:{scene::A,scene::G,scene::D})expected|=1u<<(7*d+bar);
  expected&=~(1u<<scene::A);
  assert(seen==expected && flock);
  // Verify the actual header pixels, including the halo around feathers.
  for(bool preview:{false,true})for(unsigned seed=0;seed<256;++seed){
    Visit bird;
    assert(bird.land(v,0,seed*257,preview));
    assert(bird.digit!=0 || bird.bar!=scene::A);
    Canvas before,after;
    before.draw(v);
    after=before;
    bird.draw(after,v,3100);
    for(int y=0;y<10;++y)for(int x=0;x<17;++x)
      assert(after.pixels[64*y+x]==before.pixels[64*y+x]);
  }
}

static void previews(){
  Perch birds;
  Life scheduler;
  View v=face(22,28);
  Canvas plain;
  plain.draw(v);
  constexpr int bars[]={scene::A,scene::G,scene::D};
  bool covered=false;
  // With the header three rows higher only some perches intersect a glyph.
  // Cycle all 11 sockets for each of the three preferred bars.
  for(unsigned n=0;n<33;++n){
    const uint32_t start=UINT32_MAX+n*10000u;
    scheduler.test(Birds,start);
    for(int age=0;age<length(Birds);age+=50){
      const uint32_t now=start+age;
      auto street=scheduler.schedule(now,42,age,true,false,false,0,true,false);
      assert(street.scene==Birds);
      Canvas frame=plain;
      birds.draw(frame,v,street,now,42,false,true);
      const auto& b=birds.sample;
      assert(street.scene==Live && b.active && b.started==start);
      assert(b.species==int(n%3) && b.bar==bars[n%3]);
      bool seated=uint32_t(age)>=Visit::approachMs && uint32_t(age)<b.stay;
      const int x=digitX[b.digit]+6,feet=offY[b.bar]-2;
      Canvas sprite;
      if(seated)drawBird(sprite,b.species,x,feet,b.right,false,age);
      for(int i=0;i<4096;++i)if(plain.pixels[i]!=frame.pixels[i]){
        if(plain.pixels[i])assert(i/64<=6);
        if(!seated)continue;
        if(sprite.pixels[i]){
          assert(abs(i%64-x)<=3 && i/64<=feet && i/64>=feet-6);
          if(plain.pixels[i])covered=true;
        }else{
          // A one-pixel halo may dim neighbouring calendar strokes.
          assert(i/64<=6 && plain.pixels[i] && i>=64 && i%64 && i%64<63);
          assert(sprite.pixels[i-1] || sprite.pixels[i+1] ||
                 sprite.pixels[i-64] || sprite.pixels[i+64]);
        }
      }
      if(seated)for(int dx:{-1,1}){
        assert(frame.pixels[feet*64+x+dx]);
        assert(plain.pixels[(feet+1)*64+x+dx]);
      }
    }
    assert(birds.sample.leaving);
    scheduler.update(start+length(Birds));
    assert(scheduler.preview==Live);
  }
  assert(covered);
  Frame flock{Birds,3000};
  birds.draw(plain,face(11,11),flock,90000,43,false,true);
  assert(!birds.sample.active && flock.scene==Birds);
}

// Find the first millisecond that a member of the relevant crew reaches
// the foot of the ladder, independently of the visitor's disturbance test.
static void workers(){
  for(bool lively:{false,true})for(int minute:{28,29,59}){
    View v=face(23,minute);
    v.lively=lively;
    v.phase=0;
    v.after=face(minute==59?0:23,(minute+1)%60).live;
    Plan p(v);
    int arrival[4]={end,end,end,end};
    for(int i=0;i<p.count;++i){
      const auto& j=p.crew[i];
      int t=0;
      while(t<turn && p.position(j,t)<-4)++t;
      assert(t>0 && t<turn && p.position(j,t)==-4);
      if(t<arrival[j.digit])arrival[j.digit]=t;
    }
    for(int d=0;d<4;++d){
      Visit b;
      for(int seed=0;seed<12;++seed)if(b.land(v,0,seed,false) && b.digit==d)break;
      assert(b.active && b.digit==d);
      const bool changed=minute==59 || (minute==29 && d>=2) || d==3;
      assert((arrival[d]<end)==changed);
      auto show=[&](int t){
        v.phase=t;
        v.live=t<turn?v.before:v.after;
        Canvas c;
        c.draw(v);
        b.draw(c,v,30000+t);
      };
      show(0);
      assert(!b.leaving);
      if(!changed){
        show(arrival[3]);
        assert(b.active && !b.leaving);
        show(turn);
        assert(b.active && !b.leaving);
      }
      show(arrival[d]-1);
      assert(b.active && !b.leaving);
      if(changed){
        show(arrival[d]);
        assert(b.leaving && b.launched==30000u+arrival[d]);
        show(arrival[d]+Visit::escapeMs);
        assert(!b.active);
      }
      v.live=v.before;
    }
  }
}

static void persistence(){
  Perch birds;
  Canvas c;
  // Only the hour tens have a horizontal bar. A second Birds slot must
  // not restart the visit after the minute ones change.
  auto v=face(21,11);
  const uint32_t start=UINT32_MAX-45000u;
  uint32_t minute=1;
  for(;minute<100 && !birds.live.active;++minute){
    Frame first{Birds,3000};
    birds.draw(c,v,first,start+3000,minute,true,false);
  }
  auto& b=birds.live;
  assert(b.active && b.started==start && b.digit==0 && b.bar!=scene::A && b.stay>60000);
  v=face(21,12);
  Frame next{Birds,500};
  birds.draw(c,v,next,start+60000,minute,true,false);
  assert(next.scene==Live && b.active && !b.leaving && b.started==start);
  const uint32_t takeoff=start+b.stay;
  b.draw(c,v,takeoff-1);
  assert(b.active && !b.leaving);
  b.draw(c,v,takeoff);
  assert(b.active && b.leaving && b.launched==takeoff);
  b.draw(c,v,takeoff+Visit::escapeMs-1);
  assert(b.active);
  b.draw(c,v,takeoff+Visit::escapeMs);
  assert(!b.active);
}

int main(){
  {
    View v=face(22,28);
    Perch p;
    assert(p.live.land(v,0,0,false) && p.live.bar==scene::A);
    Frame pass{Plane,10300,true,true,2,Destination("PARIS"),4,Destination("DUBLIN")};
    Canvas c,expected;
    c.draw(v);
    p.draw(c,v,pass,21000,55,true,false);
    assert(pass.flight() && pass.labelDrawn);
    pass.skyBackdrop(c,{},nullptr,Weather::Clear);
    p.live.draw(expected,v,21000,true);
    int lit=0;
    Canvas raised,plain;
    plain.draw(v);
    FlightLabel::departure(raised,"DUBLIN",pass.age,0);
    for(int k=0;k<5*64;++k){
      if(k%64<17){assert(c.pixels[k]==plain.pixels[k]);continue;}
      assert(c.pixels[k]==(raised.pixels[k]?raised.pixels[k]:expected.pixels[k]));
      lit+=bool(c.pixels[k]);
    }
    for(int k=5*64;k<digitTop*64;++k)assert(c.pixels[k]==(k%64<17?plain.pixels[k]:expected.pixels[k]));
    for(int x=0;x<64;++x)assert(c.pixels[digitTop*64+x]==plain.pixels[digitTop*64+x]);
    assert(lit>20 && p.live.active && !p.live.leaving);
  }
  sockets();
  previews();
  workers();
  persistence();
  puts("Perches: 1440 times, hidden digits, previews, calendar, crew, departure and rollover OK");
}
