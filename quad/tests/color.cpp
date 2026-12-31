#include "QuadColor.hpp"
#include "../esp-hub75/src/platforms/gdma/QuadPulse.hpp"
#include "Panorama.hpp"
#include <array>
#include <cassert>
#include <cstdio>
#include <set>

namespace {
// Integrate a real scan cycle, including the last latch held into the
// first transfer of the next row. No assumed bit weights in this model.
int light(int q,int driver){
  constexpr int transfers[]={0,1,2,3,4,5,5,6,6,6,6};
  int total=0,latched=6;
  for(int transfer:transfers){
    const int width=quad::pulseTicks(transfer,driver);
    const int begin=(256-width)/2,end=(256+width)/2;
    assert(begin>=8 && end<=248);
    if(q&(1<<latched))total+=end-begin;
    latched=transfer;
  }
  return total;
}

int decode(uint8_t v){return v*127/255;}

void checkOutput(){
  for(int d=0;d<=15;++d)for(int q=0;q<128;++q)assert(light(q,d)==q*d);
  quad::ColorOutput curve;
  uint16_t previous[256]{};
  int last=0;
  for(int setting=1;setting<=1000;setting++){
    curve.set(setting*.1f);
    assert(curve.driver>=1 && curve.driver<=15);
    int white=curve.light[255]*curve.driver;
    assert(white>last && white<=1905*64);
    last=white;
    if(setting==84)assert(curve.driver==2 && white>=236*64 && white<=237*64);
    for(int c=0;c<256;c++){
      if(setting<=12)assert(curve.light[c]>=previous[c]);
      previous[c]=curve.light[c];
      if(setting<=5)assert(!(curve.light[c]&63));
      if(setting>=12){
        const float s=c/255.f;
        const float lin=s<=.04045f?s/12.92f:powf((s+.055f)/1.055f,2.4f);
        const float ticks=setting<=450 ? setting*2.816f : 1267.2f+(setting-450)*(637.8f/550.f);
        assert(curve.light[c]==int(lin*(std::min(ticks/curve.driver,127.f)*64.f)+.5f));
      }
      int sum=0;
      for(int y=0;y<8;y++)for(int x=0;x<8;x++){
        uint32_t coded=curve.apply(c*0x010101u,x,y);
        assert(coded==(coded&255)*0x010101u);
        if(!c)assert(!coded);
        sum+=decode(coded);
      }
      assert(sum==curve.light[c]);
      if(c)assert(curve.light[c]>=curve.light[c-1]);
    }
  }
  curve.set(NAN);
  assert(curve.tenths==1);
}
void bedside(){
  quad::ColorOutput curve;
  static pixel::Panel frame;
  frame.style.city=false;
  for(int n=1;n<=5;++n){
    curve.set(.1f*n);
    assert(curve.darkSky()==1 && curve.driver==1);
    for(unsigned rgb:{0x040911u,0x101a30u,0x664a81u,0x1ec700u,0x7facffu,0xffffffu}){
      const auto target=curve.apply(rgb,0,0);
      if(rgb<=0x101a30u)assert(!target);
      if(rgb==0xffffffu && n==1)assert(decode(target)==5);
      for(int y=0;y<128;++y)for(int x=0;x<128;++x)
        assert(curve.apply(rgb,x,y)==target);
    }
    // At night only actual stars may light the clear sky. The moon,
    // animated precipitation and buildings are separate layers.
    pixel::cityscape(frame,12000,-24,225,-30,195,0,false,0,0,0,12,45,45,curve.darkSky());
    int count=0;
    for(int y=0;y<116;++y)for(int x=16;x<144;++x){
      if(!curve.apply(frame.at(x,y),x,y))continue;
      bool star=false;
      for(auto &s:pixel::panorama::stars)star|=x==s[0]&&y==s[1];
      assert(star);
      ++count;
    }
    assert(count>0);
  }
  curve.set(3.3f);
  assert(curve.darkSky()==0);
  puts("PASS: solid colours at 0.1-0.5%, clear night sky, no extra lit LEDs, original curve from 1.2%");
}

void sky(){
  quad::ColorOutput curve;
  curve.set(8.4f);
  std::set<std::array<int,3>> gradients,old;
  // Visible brightness boundaries of the previous CIE1931 transfer.
  constexpr int edges[]={10,40,70,103,144,171,193,212,228,242,255};
  for(int y=0;y<96;y++){
    const uint32_t c=pixel::panorama::sky[y][0];
    std::array<int,3> a{},b{};
    for(int j=0;j<3;j++){
      const auto v=uint8_t(c>>(j*8));
      const int bits=j==1?6:5;
      const int packed=v>>(8-bits);
      const int expanded=(packed<<(8-bits))|(packed>>(2*bits-8));
      for(int edge:edges)a[j]+=expanded>=edge;
      for(int u=0;u<8;u++)for(int x=0;x<8;x++)
        b[j]+=light(decode(curve.apply(c,x,u)>>(j*8)),curve.driver);
    }
    gradients.insert(b);old.insert(a);
  }
  assert(gradients.size()>60 && gradients.size()>old.size()*4);
  printf("PASS: 128 scan weights, 1000 brightness settings, night sky %zu -> %zu distinct RGB tile averages at 8.4%%\n",
         old.size(),gradients.size());
}
}
int main(){checkOutput();bedside();sky();}
