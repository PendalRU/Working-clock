#include "CityLife.hpp"
#include <cassert>
#include <cstdio>

using namespace crew;

static Ink emitted(Ink ink,Level level){
  Ink rgb=level.apply(ink),out=0;
  for(int shift:{16,8,0})out|=Ink(curve.weight[(rgb>>shift)&255])<<shift;
  return out;
}

int main(){
  View v;
  v.live=v.before=v.after={11,45,24,29,12,2};
  Canvas night,prev,frame;
  night.draw(v);
  constexpr int wall=(floorY-1)*64,foundation=floorY*64;
  assert(night.pixels[wall]==0x10234f);
  assert(night.pixels[wall+4]==0x0b5365);
  assert(night.pixels[wall+8]==0x4b2b70);
  for(int b=0;b<16;++b)
    assert(night.pixels[foundation+4*b]==shade(night.pixels[wall+4*b],145));
  prev=night;
  // Hide the disc to isolate changes to the buildings, windows and paving.
  for(int a=-900;a<=1500;a++){
    float angle=a*.01f;
    Horizon sky{{angle-.1f,90},{},true};
    v.setSky(sky,angle+.1f,.5f,v.live,false);
    assert(!v.horizon.valid && fabsf(v.horizon.sun.altitude-angle)<.00001f);
    frame.draw(v);
    for(int i=0;i<4096;i++){
      if(i/64<46||a<=-800)assert(frame.pixels[i]==night.pixels[i]);
      for(int shift:{0,8,16}){
        int diff=int((frame.pixels[i]>>shift)&255)-int((prev.pixels[i]>>shift)&255);
        // The small reflected highlight under each paving joint uses
        // 315/256 gain, so one input step can become two on these 12 LEDs.
        bool highlight=i/64==floorY+2 && i%64<62 && (i%64)%5==3;
        assert(abs(diff)<=(highlight?2:1));
      }
    }
    for(int n=1;n<=10;n++){
      Ink last=0;
      for(int b=0;b<16;b++){
        Ink c=emitted(frame.pixels[wall+b*4],brightness(n/10.f));
        assert(c!=0 && c!=last);
        last=c;
      }
    }
    prev=frame;
  }
  const Canvas day=frame;
  for(int b=0;b<16;b++){
    Ink color=day.pixels[wall+b*4];
    assert(day.pixels[foundation+b*4]==shade(color,145));
    assert((color>>16)>((color>>8)&255) && (color>>16)>(color&255));
  }
  for(int hour:{0,6,9,12,17,20,23}){
    v.setSky({},-90,0,Clock{hour},true);
    assert(!v.horizon.valid);
    frame.draw(v);
    const Canvas& expected=hour>=9&&hour<=17?day:night;
    for(int i=0;i<4096;i++)assert(frame.pixels[i]==expected.pixels[i]);
  }
  using namespace crew::city;
  for(Scene scene:{Sunrise,Sunset,Moonrise})for(int age:{0,length(scene)-1}){
    Frame{scene,age}.prepare(v);
    frame.draw(v);
    const bool warm=(scene==Sunrise && age>0)||(scene==Sunset && age==0);
    for(int b=0;b<16;b++){
      int i=wall+b*4;
      assert(frame.pixels[i]==(warm?day:night).pixels[i]);
    }
  }
  puts("Daylight: 2401 sun elevations, 10 dimming steps, night, previews and fallback OK");
}
