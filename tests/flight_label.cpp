#include "FlightLabel.hpp"
#include <cassert>
#include <cstring>

using namespace crew;
using crew::city::FlightLabel;

int main(){
  constexpr int duration=FlightLabel::duration;
  static_assert(duration==14000);
  View v;
  v.before=v.after=v.live={22,38,12,29,12,2};
  v.outsideTemp=-18;
  Canvas clock;
  clock.draw(v);
  for(int ms=0;ms<=duration;ms+=50){
    Canvas frame=clock;
    FlightLabel::departure(frame,"",ms);
    assert(!memcmp(frame.pixels,clock.pixels,sizeof(clock.pixels)));
    FlightLabel::departure(frame,"DUBLIN",ms);
    for(int k=0;k<4096;++k){
      if(!ms || ms>=duration || k%64<17 || k>=7*64)
        assert(frame.pixels[k]==clock.pixels[k]);
      else if(ms>=430 && ms<=duration-430){
        Ink ink=frame.pixels[k];
        if(ink)assert(k/64>=1 && k/64<=5 && (ink==0xffffff || ink==0x66d4e8));
      }
    }
    Canvas raised=clock;
    FlightLabel::departure(raised,"DUBLIN",ms,0);
    if(ms>=430 && ms<=duration-430)
      for(int y=0;y<5;++y)for(int x=17;x<64;++x)
        assert(raised.pixels[y*64+x]==frame.pixels[(y+1)*64+x]);
  }
  // The text always reads left to right, regardless of the travel direction.
  bool softened=false;
  for(int ms=0;ms<=duration;ms+=50){
    Canvas right,left;
    sky::Layer a(right),b(left);
    FlightLabel::arrival(a,"PARIS",ms,false);
    FlightLabel::arrival(b,"PARIS",duration-ms,true);
    int white=0;
    for(int k=0;k<4096;++k){
      auto ink=right.pixels[k];
      if(ink){
        assert(k/64>=16 && k/64<=20 && ink==(ink&255)*0x10101u);
        assert((ink&255)<=52 || (ink&255)>=203);
        softened|=ink!=0xffffff;
        if((ink&255)>=203)++white;
      }
      assert(std::abs(int(ink&255)-int(left.pixels[k]&255))<=1);
    }
    if(ms==7000)assert(white>35 && FlightLabel::center(ms,false)==31.5f);
  }
  assert(softened);
  for(const char* city:{"SANTA CRUZ DE TENERIFE","MWWWWWWWWWWWWWWWWWWWWWWW"}){
    Canvas first=clock,last=clock;
    FlightLabel::departure(first,city,600);
    FlightLabel::departure(last,city,duration-600);
    assert(memcmp(first.pixels,last.pixels,sizeof(first.pixels)));
    for(int ms=600;ms<=duration-600;ms+=50){
      Canvas frame=clock,a,b;
      FlightLabel::departure(frame,city,ms);
      if(ms<=1500 || ms>=duration-1500)
        assert(!memcmp(frame.pixels,(ms<=1500?first:last).pixels,sizeof(frame.pixels)));
      for(int y=0;y<7;++y)for(int x=0;x<17;++x)
        assert(frame.pixels[64*y+x]==clock.pixels[64*y+x]);
      sky::Layer la(a),lb(b);
      FlightLabel::arrival(la,city,ms,false);
      FlightLabel::arrival(lb,city,ms,true);
      assert(!memcmp(a.pixels,b.pixels,sizeof(a.pixels)));
    }
  }
  puts("Flight labels: temperature, origin, scroll, destination, directions and calendar restoration OK");
}
