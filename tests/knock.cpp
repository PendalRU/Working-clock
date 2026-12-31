#include "KnockArt.hpp"
#include "Notices.hpp"
#include <cassert>
#include <cstring>
#include <initializer_list>

namespace {
struct FakeBus {
  uint8_t address=0x6a, who=5;
  uint8_t regs[16]{};
  unsigned reads=0, writes=0, samples=0;
  bool failRead=false, failWrite=false;
  int16_t xyz[3]={0,-8192,0};

  int write(uint8_t addr,const uint8_t *data,size_t size) {
    assert(addr==address && who==5 && size==2 && data[0]<16);
    ++writes;
    if(failWrite)return 1;
    regs[data[0]]=data[1];
    return 0;
  }
  int write_readv(uint8_t addr,const uint8_t *reg,size_t nr,uint8_t *out,size_t len) {
    ++reads;
    assert(nr==1 && (addr==0x6a || addr==0x6b));
    if(addr!=address || failRead)return 1;
    if(*reg==0) {
      assert(len==1);
      *out=who;
      return 0;
    }
    assert(*reg==0x35 && len==6);
    ++samples;
    for(unsigned i=0;i<3;i++) {
      out[2*i]=uint8_t(xyz[i]);
      out[2*i+1]=uint8_t(uint16_t(xyz[i])>>8);
    }
    return 0;
  }
};

struct Test {
  crew::Knock sensor;
  FakeBus bus;
  uint32_t now=0, eventAt=0;
  unsigned level=2, events=0, last=0;
  bool speaker=false;
  float custom=4.f;
  void tick(int x=0,int y=-8192,int z=0,int dt=10) {
    bus.xyz[0]=x;
    bus.xyz[1]=y;
    bus.xyz[2]=z;
    uint8_t n=sensor.poll(&bus,now,level,speaker,custom);
    if(n){assert(n==2);++events;last=n;eventAt=now;}
    now+=dt;
  }
  void wait(unsigned ms) {
    for(unsigned i=0;i<ms;i+=10)tick(i%7);
  }
  void hit(int strength=1300,unsigned interval=240) {
    tick(strength/3);
    tick(strength);
    tick(-strength/2);
    tick(strength/5);
    tick();
    tick(-strength/6);
    wait(interval-60);
  }
  bool status(const char *part) { return strstr(sensor.status(),part)!=nullptr; }
};

void hardware() {
  Test t;
  t.level=0;
  t.wait(500);
  assert(t.status("Off") && !t.bus.reads && !t.bus.writes);
  t.level=2;
  t.bus.who=0xff;
  t.wait(14990);
  assert(t.status("missing") && t.bus.reads==2 && !t.bus.writes);
  t.bus.who=5;
  t.bus.address=0x6b;
  t.wait(500);
  assert(t.status("Ready (0x6B)") && t.bus.writes==5);
  assert(t.bus.regs[2]==0x40 && t.bus.regs[3]==0x14 && t.bus.regs[6]==5 && t.bus.regs[8]==1);
  t.hit();
  t.bus.failRead=true;
  t.tick();
  assert(t.status("I2C error"));
  t.bus.failRead=false;
  t.wait(15500);
  t.hit();
  t.wait(500);
  assert(t.status("Single") && !t.events);
  t.level=0;
  t.tick();
  assert(t.status("Off") && t.bus.regs[8]==0);
  t.level=1;
  t.bus.failWrite=true;
  t.tick();
  assert(t.status("Setup failed"));
  t.bus.failWrite=false;
  t.wait(15500);
  assert(t.status("Ready"));
  for(int i=0;i<510;++i)t.tick();
  assert(t.status("No acceleration"));
  Test flat;
  for(int i=0;i<400;++i)flat.tick(0,0,0);
  assert(flat.status("No acceleration") && !flat.events);
}

void cadence() {
  for(unsigned n=1;n<=4;n++)for(unsigned gap: {120u,170u,250u,350u,440u,450u}) {
    Test t;
    t.now=0xffffffffu-770u;
    t.wait(500);
    t.hit(1300,gap);
    assert(!t.events);
    const uint32_t second=t.now;
    for(unsigned i=1;i<n;++i)t.hit(1300,gap);
    if(n>=2) {
      assert(t.events==1 && t.last==2);
      assert(t.eventAt-second>=80 && t.eventAt-second<120);
    }
    t.wait(500);
    assert(t.events==unsigned(n>=2));
    assert(t.status(n==1 ? "Single #1" : "Double #1"));
    // The lockout prevents duplicates, but must release for a fresh pair.
    t.wait(600);
    t.hit();t.hit();
    assert(t.events==unsigned(n>=2)+1 && t.status("Double #2"));
  }
  Test t;
  t.wait(500);
  t.hit(1200,700);
  t.hit(1200,700);
  assert(!t.events && t.status("Single #2"));
  t.hit();
  t.hit();
  t.wait(300);
  assert(t.events==1 && t.status("Double #3"));
  t.hit();
  t.hit();
  t.wait(600);
  assert(t.events==1);
}

void robustness() {
  for(int direction=0;direction<6;++direction) {
    Test t;
    t.wait(500);
    for(int hit=0;hit<3;++hit) {
      int values[3]={0,-8192,0};
      values[direction%3]+=direction<3 ? 1500 : -1500;
      t.tick(values[0],values[1],values[2],16);
      for(int i=0;i<20;++i)t.tick(i%4,-8192,-1,i%3 ? 9 : 17);
    }
    t.wait(600);
    assert(t.events==1 && t.last==2 && t.status("Double #1"));
  }
  for(unsigned mode=1;mode<=3;++mode)for(int strength: {18,50,145,350,800,2500}) {
    Test t;
    t.level=mode;
    t.wait(500);
    t.hit(strength);
    t.hit(strength);
    t.wait(500);
    assert(t.events==unsigned(strength >= (mode==1 ? 380 : mode==2 ? 110 : 32)));
  }
  Test t;
  t.wait(500);
  t.hit();
  t.now+=120;
  t.hit();
  t.wait(500);
  assert(!t.events);
  t.hit();
  t.level=3;
  t.hit();
  t.wait(500);
  assert(!t.events);
  t.hit();
  t.hit(1300,60); // Moving before the second impact settles cancels the pair.
  for(int i=0;i<300;++i)t.tick(8192,0,0); // Pick up and turn on its side.
  t.wait(1000);
  assert(!t.events);
  t.speaker=true;
  t.wait(500);
  for(int i=0;i<2000;++i) {
    int phase=i%160;
    bool tone=(phase>=20 && phase<50) || (phase>=62 && phase<92);
    t.tick(tone ? (i%2 ? 600 : -600) : i%5);
  }
  t.wait(500);
  assert(!t.events);
  t.hit();
  t.hit();
  assert(t.last==2 && t.events==1);
  // Picking up the panel after the pair has fired must not fire it again.
  for(int i=0;i<300;++i)t.tick(8192,0,0);
  t.wait(1000);
  assert(t.last==2 && t.events==1);
}

void lightKnocks() {
  for(int n: {2,3})for(int gap: {140,220,330,430})for(int step: {5,10,15}) {
    Test t;
    t.level=3;
    t.wait(600);
    for(int k=0;k<n;++k) {
      t.tick(3,-8192,21,step);
      t.tick(-1,-8192,k%2 ? -43 : 48,step);
      t.tick(4,-8192,-18,step);
      for(int ms=3*step;ms<gap;ms+=step)
        t.tick(ms%9-2,-8192+ms%7-3,ms==105 ? 25 : ms%11-5,step);
    }
    t.wait(550);
    assert(t.events==1 && t.last==2 && t.status("Double #1") && t.status("mg"));
  }
  Test t;
  t.level=3;
  for(int i=0;i<500;++i)t.tick(i%7,-8192,0,5);
  assert(t.status("200 Hz, 4 mg"));
  // Modest continuous vibration should raise the threshold, then decay.
  for(int i=0;i<4000;++i)t.tick(i%2 ? -15 : 15,-8192,i%5,5);
  assert(t.sensor.gesture.threshold2>45*45 && !t.events);
  t.wait(5500);
  assert(t.sensor.gesture.threshold2==32*32);
  // One short tap followed by mechanical ringing cannot cause a snooze.
  for(int i=0;i<50;++i) {
    int a=150-i*3;
    t.tick(i%2 ? a : -a,-8192,1,5);
  }
  t.wait(500);
  assert(!t.events);
  t.hit(42);t.hit(38);t.wait(550);
  assert(t.events==1 && t.status("Double") && t.status("5 mg"));
}

// A 234 mg peak and a long tail like the panel recording. Sweep the
// unknown resonance, cadence and display phase using synthetic signals.
void panelRing() {
  int cases=0;
  for(float limit:{4.f,24.5f})for(int count:{1,2,3,4})
  for(int hz:{5,6,8,10,12,15,20,23,26,30})
  for(int gap:{140,200,250,300,350,410})for(int shift=0;shift<50;shift+=5){
    crew::KnockGesture detector;
    crew::KnockScope trace;trace.begin(0);
    int reports=0;
    for(int ms=0;ms<3000;ms+=5+((ms*37+shift*31)%5)+(ms%41==0?5:0)){
      float swing=0,contact=0;
      for(int tap=0;tap<count;++tap) {
        int age=ms-500-shift-tap*gap;
        if(age<0)continue;
        swing+=234*expf(-age/560.f)*cosf(6.283185f*hz*age/1000.f);
        if(age<18)contact+=75*expf(-age/7.f);
      }
      int16_t xyz[]={int16_t(swing*8.192f+ms%11-5),-8192,int16_t(contact*8.192f+ms%9-4)};
      auto taps=detector.sample(ms,xyz,4,false,limit);
      if(taps){assert(taps==(count==1 ? 1 : 2));++reports;}
      trace.observe(ms,sqrtf(detector.sample2)/8.192f,limit,taps);
    }
    assert(reports==1);
    if(count==1){
      int bars=0;
      for(unsigned x=0;x<trace.width;++x)bars+=trace.value(x)>=limit;
      assert(bars==1 && trace.peak()<limit);
    }
    ++cases;
  }
  printf("Knock filter: %d damped panel simulations, isolated peaks and tap counts OK\n",cases);
}

void calibration() {
  using namespace crew;
  using namespace crew::knock_art;
  Test t;
  t.level=3;
  t.now=UINT32_MAX-900;
  t.wait(600);
  t.hit();
  uint32_t start=t.now;
  auto &sensor=t.sensor;
  auto &s=sensor.scope;
  sensor.calibrate(true,start);
  assert(s.active && !s.expired(start+179999u) && s.expired(start+180000u));
  assert(!strcmp(Notices::label(19),"Knock calibration"));
  t.wait(500);
  assert(s.limit>3.8f && s.limit<4.1f && t.status("Limit"));
  t.tick(22);t.wait(70);
  assert(s.peak()>2 && s.peak()<3 && !s.pattern);
  t.custom=2.5f;
  t.level=4;
  t.wait(460);
  assert(fabsf(s.limit-2.5f)<.001f);
  assert(s.peak()>2); // Keep the earlier weak tap when moving the slider.
  t.hit(47);t.hit(38);t.wait(390);
  assert(s.pattern==2 && t.status("Double") && t.status("Limit 2.5 mg") && !t.events);
  Canvas c;
  draw(c,sensor,t.now);
  int above=0,below=0,markers=0;
  for(int x=0;x<64;++x)for(int y=10;y<42;++y) {
    Ink color=c.pixels[y*64+x];
    if(color==green){++above;assert(y<42-height(s.limit));}
    if(color==cyan){++below;assert(y>42-height(s.limit));}
    if(color==amber){++markers;assert(y==42-height(s.limit));}
  }
  assert(above>=2 && markers==48 && below>0);
  t.wait(900);
  t.hit(48);t.hit(58);
  assert(s.pattern==2);
  const uint32_t detected=s.detectedAt;
  t.hit(51);t.hit(50);t.wait(400);
  assert(!t.events && s.pattern==2 && s.detectedAt==detected && t.status("Double"));
  t.wait(3400);
  assert(!s.pattern && s.peak()<1 && !t.events);
  t.hit(40);t.hit(43);
  sensor.calibrate(false,t.now);t.wait(700);
  assert(!s.active && !t.events);
  t.hit(40);t.hit(43);t.wait(680);
  assert(t.events==1 && t.last==2);

  Test off;
  off.level=0;
  off.sensor.calibrate(true,off.now);
  off.wait(600);off.hit();off.hit();off.wait(850);
  assert(!off.events && off.sensor.scope.pattern==2);
  off.sensor.calibrate(false,off.now);
  off.tick();assert(off.status("Off") && !off.bus.regs[8]);
  // Peak capture between frames, skipped bins, saturation and timer wrap.
  s.begin(UINT32_MAX-40u);
  s.observe(UINT32_MAX-39u,8.f,4,0);
  s.observe(UINT32_MAX-35u,.1f,4,0);
  assert(s.value(63)==8);
  s.observe(59u,1,4,0);
  assert(s.value(61)==8 && !s.value(62) && s.value(63)==1);
  s.observe(610u,1,4,0);
  assert(s.peak()==1 && s.value(50)==8); // Peak released, history retained.
  s.observe(10000u,.5f,4,0);assert(s.peak()==.5f);
  for(int i=1;i<=128;++i) {
    s.observe(10000u+50u*i,i%2?10999.f:.1f,i*.5f,i%3);
    draw(c,sensor,t.now);
  }
  puts("Calibration: weak signals, presets, Custom, peaks, graph, no command leakage, timeout and wrap OK");
}
}

int main() {
  hardware();
  cadence();
  robustness();
  lightKnocks();
  calibration();
  panelRing();
  puts("QMI8658: dual addresses, startup, faults, gestures, vibration, lockout and wrap OK");
}
