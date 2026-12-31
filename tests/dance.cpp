#include "Dance.hpp"
#include <cassert>
#include <cstdio>
#include <cstring>

using namespace crew;

static View change(int m){
  int next=(m+1)%1440;
  View v;
  v.before={m/60,m%60,59,28,12,1};
  v.after={next/60,next%60,0,28,12,1};
  v.live=v.before;
  v.phase=0;
  v.performers=true;
  return v;
}

static void checkShift(int m,bool lively){
  View v=change(m);
  v.lively=lively;
  Plan p(v);
  v.performers=false;
  Plan regular(v);
  assert(p.count==regular.count && p.total==regular.total);
  int assigned=0,roles=p.count;
  for(int d=0;d<4;++d)roles+=p.helpers[d];
  for(int i=0;i<16;i++)if(p.owner[i]){
    int bit=1<<(p.owner[i]-1);
    assert(!(assigned&bit));assigned|=bit;
  }
  assert(__builtin_popcount(assigned)==(roles<4?roles:4));
  Pose prev[16]{};
  bool trip[16]{},hasLoad[16]{},needsDepot[16]{};
  for(int t=0;t<end;t+=50){
    for(int d=0;d<4;d++){
      // Lively street teams may feed a different socket first. Keep
      // the same bar count and never disturb a fixed segment.
      unsigned mask=p.mask(d,t),other=regular.mask(d,t);
      unsigned fixed=p.from.digits[d]&p.to.digits[d];
      assert((mask&fixed)==fixed && !(mask&~(p.from.digits[d]|p.to.digits[d])));
      assert(__builtin_popcount(mask)==__builtin_popcount(other));
      if(!lively || t<p.begin || t>=turn)assert(mask==other);
    }
    int count=0;
    Pose all[16]{};
    bool load[16]{};
    auto record=[&](int role,Pose a,bool bar){
      needsDepot[role]|=bar;
      if(bar && t>=p.begin-50 && t<=turn)assert(!a.emptyTrip);
      if(a.dancing)assert(p.owner[role] && a.feet==floorY && a.x==Plan::home(p.owner[role]-1));
      if(p.owner[role] && (t==0 || t==end-50))assert(a.dancing);
      if(t>0){
        auto b=prev[role];
        assert(abs(b.x-a.x)+abs(b.feet-a.feet)<=7);
        if((t<p.begin || t>turn) && hasLoad[role]!=(bar && !a.emptyTrip))
          assert(a.x<-5 || a.x>68);  // All eleven pixels clear of the screen.
      }
      trip[role]|=a.x<-5 || a.x>68;
      prev[role]=a;hasLoad[role]=bar && !a.emptyTrip;
      if(a.x>=0 && a.x<64){
        for(int i=0;i<count;++i){
          int dx=abs(a.x-all[i].x),dy=abs(a.feet-all[i].feet);
          if(a.feet>=52 || all[i].feet>=52){
            assert(dx>=6 || dy>=8);
            if(load[i] && hasLoad[role])assert(dx>=11 || dy>=3);
          }
        }
        load[count]=hasLoad[role];all[count++]=a;
      }
    };
    for(int i=0;i<p.count;i++){
      auto& j=p.crew[i];
      auto a=p.pose(j,t);
      assert(p.stock(i,t)<=1);
      record(i,a,p.stock(i,t));
      if(i && j.level && p.crew[i-1].digit==j.digit && a.climbing && (t<p.begin || t>=turn)){
        auto b=p.pose(p.crew[i-1],t);
        assert(b.climbing && b.feet+9<=a.feet);
      }
    }
    for(int i=0;i<p.total;++i){
      auto& z=p.moves[i];
      if(z.porter<0)continue;
      auto a=p.porter(z,t);
      if(t>=z.start && t<z.stop)assert(a.x==p.crew[z.giver].x());
      record(Plan::porterId(z),a,z.supply()?t<z.start:t>=z.stop);
    }
    for(int i=0;i<4;i++)if(!(assigned&(1<<i))){
      for(int k=0;k<count;k++)if(all[k].feet>=49)assert(abs(all[k].x-Plan::home(i))>=6);
    }
  }
  for(int i=0;i<16;++i)if(p.owner[i])
    assert(trip[i]==needsDepot[i]);
}

int main(){
  for(int m=0;m<1440;m++)checkShift(m,true);
  for(int m=0;m<60;m++)checkShift(m,false);
  Canvas c,empty;
  for(int minute:{32,34,37,39,59})for(int stop:{500,3000,6000,11100,16000,20500}){
    DanceStage show;
    auto local=[&](int64_t sec){return Clock{19+int((minute+sec/60)/60),int((minute+sec/60)%60),int(sec%60),28,12,1};};
    for(int t=0;t<=23700;t+=50){
      View v;
      realTime(v,46+t/1000,t%1000,true,local);
      show.draw(c,v,0xfffff000u+t,t<stop);
      if(t==stop && stop==20500)assert(show.full());
      if(t==stop+900 && stop==20500)assert(!show.full() && show.active());
      if(t==23700){empty.draw(v);assert(!show.active() && !memcmp(c.pixels,empty.pixels,sizeof(c.pixels)));}
    }
  }
  puts("Dancers cover 1440 changes, reuse four actors, collect only required loads and leave on foot after a stop.");
}
