#pragma once
#include <stdint.h>
#include <stdio.h>
#include <math.h>
#include <string.h>

namespace crew {

// Compare the leading edge with the vibration already present. The three
// newest 10 ms buckets belong to the attack, so a rising tap can reach
// full strength. Use real time even when display work delays an I2C poll.
struct KnockFront {
  static constexpr unsigned size=13;
  struct Bin {float amplitude[3]{}, speed[3]{};};
  Bin history[size]{};
  float last[3]{};
  unsigned head=0;
  uint32_t at=0;
  void clear(uint32_t now,const int16_t *xyz) {
    *this=KnockFront{};
    at=now;
    for(unsigned i=0;i<3;++i)last[i]=xyz[i];
  }
  float measure(uint32_t now,const float *rest,const int16_t *xyz,uint32_t dt) {
    uint32_t steps=(now-at)/10u;
    at+=steps*10u;
    for(unsigned i=0;i<steps && i<size;++i) {
      head=(head+1)%size;
      history[head]=Bin{};
    }
    float result=0;
    const float span=fmaxf(5.f,dt);
    // Swing along one axis must not mask a light tap across another.
    for(unsigned i=0;i<3;++i) {
      const float raw=fabsf(xyz[i]-rest[i]), delta=fabsf(xyz[i]-last[i]);
      last[i]=xyz[i];
      auto& bin=history[head];
      bin.amplitude[i]=fmaxf(bin.amplitude[i],raw);
      bin.speed[i]=fmaxf(bin.speed[i],delta/span);
      float recent=0, fastest=0, tail=0;
      for(unsigned age=3;age<size;++age) {
        const auto& prior=history[(head+size-age)%size];
        recent=fmaxf(recent,prior.amplitude[i]);
        fastest=fmaxf(fastest,prior.speed[i]);
        if(age<7)tail=recent;
      }
      float rise=raw;
      // Only remove ongoing vibration. Leave quiet intervals and the
      // measured sensor noise floor intact for calibration.
      if(recent>27.f && tail>fmaxf(12.f,.075f*recent)) {
        rise=fmaxf(0.f,raw-1.15f*recent);
        // A second impact can reverse the swing without increasing its
        // amplitude. Check how abruptly the acceleration changed too.
        if(dt<=15)rise=fmaxf(rise,delta-1.28f*span*fastest);
      }
      result+=rise*rise;
    }
    return result;
  }
};

// Keep the full trace for comparison, but release the numeric peak quickly.
struct KnockScope {
  static constexpr uint32_t timeout=180000u, binMs=50u;
  static constexpr unsigned width=64;
  float bins[width]{}, limit=0;
  unsigned head=0;
  uint32_t started=0, binStart=0, detectedAt=0, pulseAt=0;
  unsigned pulseBin=0;
  bool pulse=false;
  uint8_t pattern=0;
  bool active=false;

  void begin(uint32_t now) {
    *this=KnockScope{};
    active=true;
    started=binStart=now;
  }
  bool expired(uint32_t now) const {return active && now-started>=timeout;}
  float value(unsigned x) const {return bins[(head+1+x)%width];}
  float peak() const {
    float result=0;
    for(unsigned x=width-12;x<width;++x)result=fmaxf(result,value(x));
    return result;
  }
  void observe(uint32_t now,float mg,float threshold,uint8_t taps) {
    const uint32_t steps=(now-binStart)/binMs;
    binStart+=steps*binMs;
    if(steps>=width) {
      for(auto &bin:bins)bin=0;
      head=0;
    }else for(uint32_t i=0;i<steps;i++){
      head=(head+1)%width;
      bins[head]=0;
    }
    // A single sharp edge sometimes crosses a 50 ms column boundary.
    // Keep its strongest reading in the original column without delaying
    // the display or merging any taps separated by the 120 ms minimum.
    if(pulse && now-pulseAt>=50u)pulse=false;
    if(!pulse && mg>2.5f) {
      pulse=true;
      pulseAt=now;
      pulseBin=head;
    }
    const unsigned col=pulse ? pulseBin : head;
    if(mg>bins[col])bins[col]=mg;
    limit=threshold;
    if(taps){pattern=taps;detectedAt=now;}
    else if(now-detectedAt>=1900)pattern=0;
  }
};

// Keep a gravity vector in sensor coordinates. A tap can come from any side,
// including perpendicular to gravity. The display's rotation is irrelevant.
struct KnockGesture {
  KnockFront front{};
  static constexpr uint32_t peakMs=80, minGap=120, maxGap=450;
  uint32_t previous=0, noisy=0, lastHit=0, resetAt=0, hold=0, onset=0;
  float rest[3]{}, noise2=25.f, threshold2=0, peak2=0, sample2=0;
  uint32_t disturbance=0;
  uint8_t count=0;
  bool primed=false, rising=false;

  void reset(uint32_t now,const int16_t *xyz,uint32_t wait) {
    for(unsigned i=0;i<3;++i)rest[i]=xyz[i];
    front.clear(now,xyz);
    count=0;
    rising=false;
    primed=true;
    previous=noisy=resetAt=now;
    disturbance=now;
    hold=wait;
  }

  // Input is +/-4 g (8192 LSB/g). Only the first tap waits for a partner.
  // Singles are diagnostic only.
  uint8_t sample(uint32_t now,const int16_t *xyz,unsigned level,bool speaker,float customMg=4.f) {
    // Custom is absolute so the yellow line and the actual trigger agree.
    const float floor=level==4 ? 8.192f*customMg :
        level==1 ? 380.f : level==2 ? 110.f : 32.f;
    const float base2=floor*floor;
    if(!primed || now-previous>90) {
      sample2=0;
      threshold2=base2;
      noise2=25.f;
      reset(now,xyz,350);
      return 0;
    }
    const uint32_t dt=now-previous;
    previous=now;
    // Low, Normal, High. At rest High starts at 3.9 mg. Allow up to
    // twice the floor on a vibrating surface. Never learn from a knock.
    threshold2=level==4 ? base2 : fminf(4.f*base2,fmaxf(base2,12.25f*noise2));
    if(speaker)threshold2*=1.65f*1.65f;
    float raw2=0, gravity=0;
    for(unsigned i=0;i<3;++i) {
      const float d=xyz[i]-rest[i];
      raw2+=d*d;
      gravity+=float(xyz[i])*xyz[i];
    }
    const float energy=front.measure(now,rest,xyz,dt);
    sample2=energy;
    const bool valid=gravity>6500.f*6500.f && gravity<9900.f*9900.f;
    const bool settled=valid && energy<threshold2*.42f;
    const uint32_t quiet=now-noisy;
    // Turning the panel, sustained shaking and speaker vibration still
    // require raw checks, even when the attack has already passed.
    const bool moving=!settled || raw2>2600.f*2600.f ||
        (speaker && raw2>=threshold2*.42f);
    if(!moving)disturbance=now;
    if(!settled)noisy=now;
    if(hold && now-resetAt>=hold)hold=0;
    if(!count && valid && raw2<base2) {
      const float weight=dt/(float(dt)+(hold ? 70.f : 850.f));
      noise2+=(raw2-noise2)*weight;
    }
    if(settled || hold)rising=false;
    // The analog impulse may cross the release level one or two samples
    // before reaching its peak. A slow change of angle is not a tap.
    else if(quiet>=30) {
      rising=true;
      onset=now;
    } else if(rising && now-onset>30)rising=false;
    if(count) {
      const uint32_t elapsed=now-lastHit;
      if(elapsed<peakMs && energy>peak2)peak2=energy;
      // Confirm a pair as soon as its peak window closes and vibration
      // subsides. A panel that's still being moved cannot confirm a tap.
      const bool released=!moving && quiet>=40;
      if((count==2 && elapsed>=peakMs && released) || elapsed>maxGap) {
        const uint8_t result=released ? count : 0;
        // Keep the vibration history. Re-anchoring gravity to a sample
        // taken mid-swing creates a second artificial peak after a tap.
        count=0;
        rising=false;
        resetAt=now;
        // Ignore two more strokes in the same burst, even at the slowest
        // allowed cadence. Calibration still graphs every measured peak.
        hold=result==2 ? 2*maxGap : 50;
        return result;
      }
      // Collapse contact bounce and ringing into one impulse. A sustained
      // disturbance or a change in orientation cancels the entire gesture.
      if(moving && now-disturbance>=95) {
        reset(now,xyz,300);
        return 0;
      }
    }
    if(count<2 && rising && energy>=threshold2 &&
       (!count || now-lastHit>=minGap)) {
      rising=false;
      if(!count || energy>peak2)peak2=energy;
      ++count;
      lastHit=now;
    }
    if(!count || raw2<threshold2*.42f) {
      const float weight=dt/(float(dt)+135.f);
      for(unsigned i=0;i<3;++i)rest[i]+=(xyz[i]-rest[i])*weight;
    }
    return 0;
  }
};

struct Knock {
  KnockGesture gesture{};
  KnockScope scope{};
  float thresholdMg=4.f;
  uint8_t address=0;
  unsigned sensitivity=0, attempts=0;
  uint32_t lastTry=0, lastMotion=0, samplingAt=0, samples=0;
  bool tried=false, speaker=false, ready=false;
  int16_t previous[3]{};
  char reading[56]="Off";

  char live[68]{};
  const char *status() {
    if(!scope.active || !ready || !scope.limit)return reading;
    const char *kind=scope.pattern==2?"Double":scope.pattern==1?"Single":"Test";
    snprintf(live,sizeof(live),"%s / Peak %.1f / Limit %.1f mg",kind,scope.peak(),scope.limit);
    return live;
  }
  void calibrate(bool enable,uint32_t now) {
    if(enable)scope.begin(now);
    else scope.active=false;
    // Never let a tap straddle entry or exit, even with no change of preset.
    gesture.primed=false;
    samples=0;
  }

  // QST QMI8658A/C, sections 5.2-5.3. Never write to an unverified device.
  template<class Bus>
  static bool put(Bus *bus,uint8_t addr,uint8_t reg,uint8_t value) {
    uint8_t tx[]={reg,value};
    return bus->write(addr,tx,2)==0;
  }

  template<class Bus>
  void connect(Bus *bus,uint32_t now) {
    tried=true;
    lastTry=lastMotion=now;
    for(uint8_t addr=0x6a;addr<=0x6b;++addr) {
      uint8_t reg=0, who=0;
      if(bus->write_readv(addr,&reg,1,&who,1)!=0 || who!=0x05)continue;
      // CTRL7 stops acquisition during setup. CTRL1 enables little-endian
      // burst reads. CTRL2 selects +/-4 g at 500 Hz. CTRL5 applies a 27 Hz
      // low pass before polling at ~200 Hz. Leave gyro and interrupts off.
      if(!put(bus,addr,0x08,0) || !put(bus,addr,0x02,0x40) ||
         !put(bus,addr,0x03,0x14) || !put(bus,addr,0x06,0x05) ||
         !put(bus,addr,0x08,0x01)) {
        snprintf(reading,sizeof(reading),"Setup failed");
        return;
      }
      address=addr;
      snprintf(reading,sizeof(reading),"Starting");
      return;
    }
    snprintf(reading,sizeof(reading),"QMI8658 missing");
  }

  // Call from ESPHome's 5 ms interval. One six-byte transaction per tick
  // (~0.8 ms at 100 kHz) during normal operation. No waits or worker tasks.
  template<class Bus>
  uint8_t poll(Bus *bus,uint32_t now,unsigned level,bool amp,float customMg=4.f) {
    if(scope.active && !level)level=4;  // Temporary test while gestures are off.
    if(!(customMg>=1.f && customMg<=64.f))customMg=4.f;
    if(level!=sensitivity || speaker!=amp || (level==4 && customMg!=thresholdMg)) {
      gesture.primed=false;
      scope.pattern=0;
      thresholdMg=customMg;
      samples=0;
      if(ready)snprintf(reading,sizeof(reading),"Ready (0x%02X)",unsigned(address));
      speaker=amp;
      sensitivity=level;
      if(!level) {
        if(address)put(bus,address,0x08,0);
        address=0;
        tried=ready=false;
        snprintf(reading,sizeof(reading),"Off");
      }
    }
    if(!level)return 0;
    if(!address) {
      if(!tried || now-lastTry>=15000)connect(bus,now);
      return 0;
    }
    if(!ready && now-lastTry<40)return 0;
    uint8_t reg=0x35, data[6]{};
    const bool ok=bus->write_readv(address,&reg,1,data,6)==0;
    int16_t xyz[3];
    float gravity=0;
    for(unsigned i=0;i<3;++i) {
      xyz[i]=int16_t(uint16_t(data[2*i]) | (uint16_t(data[2*i+1])<<8));
      gravity+=float(xyz[i])*xyz[i];
      if(xyz[i]!=previous[i])lastMotion=now;
      previous[i]=xyz[i];
    }
    // At rest the ADC still has a small amount of noise. A frozen output or
    // a missing gravity vector after startup indicates a failed acquisition.
    bool valid=gravity>6500.f*6500.f && gravity<9900.f*9900.f;
    if(!ok || now-lastMotion>5000 || (!ready && !valid && now-lastTry>2500)) {
      address=0;
      ready=gesture.primed=false;
      lastTry=now;
      snprintf(reading,sizeof(reading),"%s",ok ? "No acceleration data" : "I2C error");
      return 0;
    }
    if(!ready) {
      if(!valid)return 0;
      ready=true;
      samples=0;
      snprintf(reading,sizeof(reading),"Ready (0x%02X)",unsigned(address));
    }
    if(!samples)samplingAt=now;
    const uint8_t taps=gesture.sample(now,xyz,level,amp,thresholdMg);
    if(scope.active) {
      scope.observe(now,sqrtf(gesture.sample2)/8.192f,sqrtf(gesture.threshold2)/8.192f,taps);
      return 0;
    }
    // Report the measured rate once, then update HA only on a gesture.
    if(samples!=UINT32_MAX && ++samples>1 && now-samplingAt>=2000) {
      const unsigned hz=unsigned((samples-1)*1000u/(now-samplingAt));
      if(!attempts || !strchr(reading,'#')) {
        float mg=sqrtf(gesture.threshold2)/8.192f;
        if(level==4)snprintf(reading,sizeof(reading),"Ready (0x%02X) - %u Hz, %.1f mg",
            unsigned(address),hz,mg);
        else snprintf(reading,sizeof(reading),"Ready (0x%02X) - %u Hz, %u mg",
            unsigned(address),hz,unsigned(mg+.5f));
      }
      samples=UINT32_MAX;
    }
    if(taps) {
      const char *kind=taps==2 ? "Double" : "Single";
      snprintf(reading,sizeof(reading),"Ready (0x%02X) - %s #%u, %u mg",
          unsigned(address),kind,++attempts,unsigned(sqrtf(gesture.peak2)*1000.f/8192.f+.5f));
    }
    return taps==2 ? taps : 0;
  }
};
inline Knock knock;
} // namespace crew
