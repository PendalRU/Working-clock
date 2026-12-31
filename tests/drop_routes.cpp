#include "Crew64.hpp"
#include <cassert>
#include <cstdio>

namespace {
using namespace crew;
struct Actor {
  int id;
  Pose p;
  int units;
};
int cast(const Plan& plan,int t,Actor *team){
  int n=0;
  for(int i=0;i<plan.count;++i)
    team[n++]={i,plan.pose(plan.crew[i],t),plan.stock(i,t)};
  for(int i=0;i<plan.total;++i){
    auto& m=plan.moves[i];
    if(m.porter>=0)team[n++]={Plan::porterId(m),plan.porter(m,t),m.supply()?t<m.start:t>=m.stop};
  }
  return n;
}
bool clash(const Actor& a,const Actor& b){
  int dx=abs(a.p.x-b.p.x),dy=abs(a.p.feet-b.p.feet);
  if(dx<7 && dy<10)return true;
  if(a.units && b.units && dx<11 && dy<3)return true;
  return dx<9 && dy<14 && (a.p.feet>b.p.feet?a:b).units;
}
// A long queue can shift its last porter completely outside the display.
// Measure the actual approach from the gate to the foot of the ladder or
// queue, excluding routes too short for the full width of a dropped bar.
bool visible(const Plan& p,const Actor& a,bool out){
  if(a.id<8)return true;
  for(int i=0;i<p.total;++i){
    const auto& m=p.moves[i];
    if(m.porter<0 || p.porterId(m)!=a.id)continue;
    int foot=p.queue[m.digit].footAt[out];
    auto stop=p.porter(m,out?end-foot:foot);
    return a.p.x<0 ? stop.x>=6 : stop.x<=57;
  }
  assert(false);
  return false;
}

void checkMeeting(const Plan& p){
  for(int i=0;i<p.count;++i){
    auto& j=p.crew[i];
    assert(p.pose(j,p.firstTask(i)).feet==j.feet());
    assert(p.pose(j,turn).feet==j.feet());
  }
  for(int i=0;i<p.total;++i){
    const auto& m=p.moves[i];
    if(m.across()){
      int mid=(m.start+m.stop)/2;
      auto from=p.pose(p.crew[m.giver],mid),to=p.pose(p.crew[m.taker],mid);
      assert(from.feet==floorY && to.feet==floorY && abs(from.x-to.x)==17);
    }
    if(m.porter>=0)for(int t:{int(m.start),m.stop-1})
      assert(p.porter(m,t).x==p.crew[m.giver].x());
  }
}

// Local test dates include the midnight transition into New Year's Day.
void edges(const View& v,const Plan& expected,bool out){
  constexpr int pad=Plan::recoveryMs;
  const bool spill=expected.slip[out].role>=0;
  const int base=1000000*60;
  auto clock=[&](int64_t sec){
    Clock c=sec<base?v.before:v.after;
    c.second=int(sec%60);
    return c;
  };
  for(int tick:{-pad,-1,0,1,pad-1,pad}){
    int64_t ms=1000ll*base+(out?end-turn:arrive-60000)+tick;
    auto actual=v;
    realTime(actual,ms/1000,ms%1000,true,clock);
    bool normal=out?tick<0:tick>=0;
    bool extended=spill && (out?tick<pad:tick>=-pad);
    if(!normal && !extended){
      assert(actual.phase<0 && !actual.edgeMs);
      continue;
    }
    int position=(out?end:0)+tick;
    assert(actual.phase>=0 && actual.phase<end);
    assert(actual.phase+actual.edgeMs==position);
    Plan p(actual);
    assert(p.slip[out].role==expected.slip[out].role && p.slip[out].at==expected.slip[out].at);
    assert(p.seed==expected.seed);
    if(position==-pad || position==end+pad-1){
      Actor team[16]{};
      int n=cast(p,actual.phase,team);
      for(int i=0;i<n;++i)assert(team[i].p.x<-5 || team[i].p.x>68);
    }
  }
}

void stats(){
  int carriers[2][2]{},drops[2][2]{},base=0,bad=0,hidden=0,wrong=0,skipped=0;
  for(int mask:{3,2,1,0})for(int day=1;day<=31;++day)for(int minute=0;minute<1440;++minute){
    View v;
    v.before={minute/60,minute%60,59,day,12,2};
    bool january=day==31 && minute==1439;
    v.after={(minute+1)/60%24,(minute+1)%60,0,january?1:day+(minute==1439),january?1:12,2};
    if(!(mask&1))v.hour=0;
    if(!(mask&2))v.minute=0;
    v.phase=0;
    Plan plain(v);
    v.drops=true;
    Plan plan(v);
    assert(plan.count==plain.count && plan.total==plain.total && plan.bridges==plain.bridges);
    assert(plan.seed==plain.seed);
    checkMeeting(plan);
    for(int out=0;out<2;++out){
      Actor team[16]{},original[16]{};
      int count=cast(plain,out?end:0,team);
      auto s=plan.slip[out];
      if(day==30 || minute==1439)edges(v,plan,out);
      bool eligible=false;
      for(int i=0;i<count;++i)if(team[i].units){
        if(!visible(plain,team[i],out)){++skipped;continue;}
        ++carriers[out][team[i].id>=8];
        if(team[i].id==s.role)eligible=true;
      }
      if(s.role<0)continue;
      assert(eligible);
      ++drops[out][s.role>=8];
      int first=out?end-s.at:s.at-Plan::recoveryMs;
      bool collision=false;
      int spillX=-1,duration=0;
      for(int tick=out?turn:-Plan::recoveryMs;tick<=(out?end+Plan::recoveryMs:turn-1);tick+=20){
        int t=std::max(0,std::min(end-1,tick));
        plan.edgeMs=tick-t;
        cast(plan,t,team);
        for(int i=0;i<count;++i){
          const auto& a=team[i];
          assert(a.units==0 || a.units==1);
          if(a.id==s.role && tick>=first && tick<first+Plan::recoveryMs){
            if(spillX<0)spillX=a.p.x;
            duration+=20;
            if(a.p.spill!=tick-first || !a.units || a.p.x!=spillX || a.p.step || a.p.feet!=floorY){
              if(wrong++<5)printf("pose %d day %d %02d:%02d role %d t=%d x=%d feet=%d step=%d age=%d\n",mask,day,minute/60,minute%60,s.role,tick,a.p.x,a.p.feet,a.p.step,a.p.spill);
            }
          }else assert(a.p.spill<0);
          if(collision)continue;
          for(int k=0;k<i;++k){
            const auto& b=team[k];
            if(!clash(a,b))continue;
            if((a.p.x<-5 && b.p.x<-5)||(a.p.x>68 && b.p.x>68)){++hidden;continue;}
            cast(plain,t,original);
            if(clash(original[i],original[k])){++base;continue;}
            if(bad++<10)printf("new collision mask=%d day=%d %02d:%02d out=%d spill=%d at=%d t=%d: %d (%d,%d;%d) vs %d (%d,%d;%d)\n",mask,day,minute/60,minute%60,out,s.role,s.at,tick,a.id,a.p.x,a.p.feet,a.units,b.id,b.p.x,b.p.feet,b.units);
            collision=true;
            break;
          }
        }
      }
      assert(duration==Plan::recoveryMs && spillX>=5 && spillX<=58);
    }
  }
  for(int out=0;out<2;++out)for(int k=0;k<2;++k){
    double rate=100.*drops[out][k]/carriers[out][k];
    printf("%s %s drops %d of %d visible trips (%.2f%%)\n",out?"Outgoing":"Incoming",
           k?"porter":"climber",drops[out][k],carriers[out][k],rate);
    assert(rate>=4.4 && rate<=5.6);
  }
  printf("31 days, all visibility modes. Baseline %d, new collisions %d, offscreen %d, invalid recoveries %d, excluded trips %d\n",base,bad,hidden,wrong,skipped);
  fflush(stdout);
  assert(!bad && !wrong);
}
}
int main(){stats();}
