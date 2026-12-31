#include "Dial.hpp"
#include "Schedule.hpp"
#include <cassert>
#include <cstdio>

namespace {
using namespace pixel;
using namespace pixel::dial;

struct Stats {
  int total=0,entrance=0,exit=0,crossed=0;
  int combinations[4]{};
  void add(int from,int to){
    ++total;
    entrance+=from>0;
    exit+=to>0;
    crossed+=from!=to;
    ++combinations[2*(from>0)+(to>0)];
  }
  void check()const{
    assert(total>100);
    for(int count:{entrance,exit,crossed}){
      // Every actor, including repeated helmet colours in the large
      // relays, must be able to use both sides and all four combinations.
      assert(std::abs(count-total*.5)<3*std::sqrt(double(total)));
    }
    for(int n:combinations)assert(n>0);
  }
  void report(const char *name)const{
    std::printf("%s: %d workers, right in %.2f%%, right out %.2f%%, opposite gates %.2f%%, LL/LR/RL/RR %d/%d/%d/%d\n",
        name,total,100.*entrance/total,100.*exit/total,100.*crossed/total,
        combinations[0],combinations[1],combinations[2],combinations[3]);
  }
};

int oldSide(const Play &part,int id){
  auto x=part.route+uint32_t(id)*0x9e3779b9u;
  x^=x>>16;x*=0x85ebca6bu;x^=x>>13;
  int direction=part.tape->walks[id].side;
  if(part.route&&!part.full&&!part.tape->walks[2].side&&(x>>31))direction=-direction;
  return direction;
}

void distribution(){
  Stats before,after,oldTeam,newTeam,roles[25][11]{};
  int drops=0,eligible=0,staggered=0,overlap=0,rawOverlap=0,peakWait=0;
  constexpr int days=180;
  for(int m=0;m<1440*days;++m){
    const int minute=m%1440,next=(minute+1)%1440;
    const auto key=Schedule::workKey(m+1,false,0x52721u);
    Work w;
    w.plan(minute,next,-1,key);
    Work::Streets roads;
    w.streets(roads,true);
    int lane[32],raw[32],actual[32],n=0;
    for(int k=0;k<w.count;++k){
      const auto &part=w.parts[k];
      auto walks=part.tape->walks;
      const int clip=int(part.tape-models::clips);
      auto legs=roads.legs+roads.begin[k];
      for(int j=0;walks[j].side;++j){
        const auto &walk=walks[j];
        const auto &leg=legs[j];
        assert(n<32&&j<22&&walk.out==(j&1));
        if(!walk.out){
          const int a=oldSide(part,j),b=oldSide(part,j+1);
          before.add(a,b);
          after.add(legs[j].side,legs[j+1].side);
          roles[clip][j/2].add(legs[j].side,legs[j+1].side);
          if(part.full||w.count>1||walks[2].side){
            oldTeam.add(a,b);
            newTeam.add(legs[j].side,legs[j+1].side);
          }
        }
        const int base=part.dx+walk.x;
        const int path=std::abs(gate(leg.side)-base)-23;
        const int budget=walk.out?walkEndMs(next,true)/50+299-walk.frame:walk.frame+59;
        const int available=budget-(leg.drop?recovery:0)-leg.wait;
        assert(std::abs(leg.side)==1 && leg.wait<=maxWait);
        assert(available>=walkFrames(base,gate(leg.side)));
        const bool canDrop=walk.radius && path>=66 &&
            (walk.out?520-walk.frame:walk.frame+60)>(path+22)*4/5+35;
        assert(!leg.drop||canDrop);
        drops+=leg.drop;
        eligible+=canDrop;
        staggered+=leg.wait!=0;
        peakWait=std::max(peakWait,int(leg.wait));
        lane[n]=2*walk.out+(leg.side>0);
        raw[n]=5*((walk.out?walk.frame:-walk.frame)+(leg.drop?recovery:0))+4*path;
        actual[n]=raw[n]+leg.wait*5;
        for(int i=0;i<n;++i)if(lane[i]==lane[n]){
          rawOverlap+=std::abs(raw[n]-raw[i])<24;
          overlap+=std::abs(actual[n]-actual[i])<24;
        }
        ++n;
      }
    }
  }
  for(int clip=0;clip<25;++clip)
    for(int j=0;models::clips[clip].walks[2*j].side;++j)roles[clip][j].check();
  before.report("Previous");
  after.report("Lively");
  oldTeam.report("Previous, teams");
  newTeam.report("Lively, teams");
  std::printf("%d days, %d/%d eligible drops, %d spaced trips, max delay %d ms, close gate crossings %d -> %d\n",
      days,drops,eligible,staggered,peakWait*50,rawOverlap,overlap);
  after.check();
  newTeam.check();
  assert(oldTeam.crossed<oldTeam.total/10);
  assert(std::abs(double(drops)/eligible-.05)<.003);
  assert(rawOverlap>100 && overlap*100<rawOverlap);
}

void boundaries(){
  int longReturns=0;
  for(int minute=0;minute<1440;++minute){
    const auto key=Schedule::workKey(minute+1,false,0x11091u);
    const int next=(minute+1)%1440;
    for(bool lively:{false,true}){
      Work a,b;
      a.plan(minute,next,-17999,key,lively);
      b.plan(minute,next,walkEndMs(next,lively)-1,key,lively);
      Work::Streets early,late;
      a.streets(early,lively);b.streets(late,lively);
      assert(a.count==b.count);
      for(int k=0;k<a.count;++k){
        auto &part=a.parts[k];
        assert(part.tape==b.parts[k].tape);
        for(int j=0;part.tape->walks[j].side;++j){
          const auto &x=early.legs[early.begin[k]+j];
          const auto &y=late.legs[late.begin[k]+j];
          assert(x.side==y.side&&x.wait==y.wait&&x.drop==y.drop);
          if(!lively)assert(x.side==part.tape->walks[j].side&&!x.wait&&!x.drop);
        }
      }
    }
  }
  for(int i=0;i<32;++i){
    Work w;
    w.plan(599,600,10999,Schedule::workKey(i+600,false,0x583119u));
    Panel p;
    w.paint(p);
    longReturns+=std::any_of(std::begin(p.pixels),std::end(p.pixels),[](auto c){return c!=0;});
    w.plan(599,600,walkEndMs(600,true)-1,Schedule::workKey(i+600,false,0x583119u));
    std::fill_n(p.pixels,160*120,0);
    w.paint(p);
    for(auto c:p.pixels)assert(!c);
  }
  assert(longReturns>0);
}
}

int main(){distribution();boundaries();}
