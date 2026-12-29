// Simulated TX only. A request for an input channel fails the test.
#include "BoardSound.hpp"
#include <cassert>
#include <cstdio>
#include <initializer_list>
using crew::BoardSound;
using crew::sound;
namespace {
uint32_t now=0xffffff00u;
void step(BoardSound::Mode mode,float volume=35.f,unsigned available=1) {
  now+=10;
  sim::available=available;
  sound.service(now,mode,volume);
  assert(!sim::rxRequests);
}
void released(){
  assert(!sim::tx.allocated && !sim::tx.running && !sim::amplifier);
  assert(sim::tx.opened==sim::tx.closed);
  assert(!sound.channel && !sound.samples && !sound.amp);
  assert(sound.mode==BoardSound::Quiet);
  for(auto x:sound.block)assert(!x);
}
void playback(){
  sound.setup();
  for(int n=0;n<10;++n)step(BoardSound::Quiet);
  released();
  assert(!sim::tx.opened && !sim::writes && !sim::starts);
  // Cross the uptime rollover and check every sample against the shared tone.
  bool nonzero=false;
  for(unsigned n=0;n<160;n++){
    float volume=n<36?35.f:100.f;
    step(BoardSound::Play,volume);
    assert(sim::tx.running && !sound.fault && sound.mode==BoardSound::Play);
    assert(sim::amplifier==(n>11));
    assert(sim::writes==n+1 && sound.samples==(n+1)*160);
    float gain=volume*.01f*fminf(1.f,.24f+(n*160)/480000.f);
    for(unsigned i=0;i<160;i++){
      auto expected=crew::alertSample(n*160+i,gain);
      assert(sim::output[2*i]==expected && sim::output[2*i+1]==expected);
      if(expected)nonzero=true;
    }
  }
  assert(nonzero && sim::starts==1 && sim::tx.opened==1);
  step(BoardSound::Play,35,0);
  assert(sound.samples==160*160 && !sound.fault);
  step(BoardSound::Play,35,9);
  assert(sim::available==3 && sound.samples==166*160);
  for(float v:{0.f,-1.f,101.f,NAN}){
    step(BoardSound::Play,v);
    assert(!sim::amplifier);
    for(auto x:sim::output)assert(!x);
  }
  step(BoardSound::Play);
  assert(sim::amplifier);
  step(BoardSound::Quiet);
  released();
}
void failures(){
  for(auto fail:{sim::Allocate,sim::Configure,sim::Enable,sim::Write}){
    sim::failure=fail;
    step(BoardSound::Play);
    assert(sound.fault);
    released();
    sim::failure=sim::None;
    for(int n=0;n<30;n++)step(BoardSound::Play);
    assert(!sound.fault && sim::amplifier && sim::tx.running);
    sim::failure=sim::Write;
    step(BoardSound::Play);
    assert(sound.fault);
    released();
    sim::failure=sim::None;
    step(BoardSound::Quiet);
    assert(!sound.fault);
    released();
  }
}
}
int main(){
  playback();
  failures();
  assert(!sim::rxRequests);
  puts("Alarm output: TX only, no RX, unchanged tone and gain, startup, timeout and cleanup OK");
}
