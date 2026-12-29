#include "Crew64.hpp"
#include <algorithm>
#include <cassert>
#include <cstring>

// Optional local reference check. Pass a quoted path to the saved header as
// CREW_REFERENCE. The ordinary suite does not require a previous checkout.
#ifdef CREW_REFERENCE
#define crew reference_clock
#include CREW_REFERENCE
#undef crew
#endif

using namespace crew;

static void preview() {
  View v;
  demo(v,7700);
  assert(v.lively);
  Plan p(v);
  v.lively=false;
  Plan original(v);
  assert(p.count==6 && p.bridges==1 && p.helpers[1]==1);
  const Move& relay=p.moves[0];
  const auto& giver=p.crew[relay.giver];
  const auto& taker=p.crew[relay.taker];
  int firstStep=relay.start+(relay.stop-relay.start)*7/100;
  assert(p.pose(giver,firstStep).feet==giver.feet());
  assert(p.pose(taker,firstStep).feet>taker.feet());
  assert(original.pose(taker,firstStep).feet==taker.feet());
  int shake=(relay.start+relay.stop)/2;
  for(const auto& worker:{giver,taker}){
    auto q=p.pose(worker,shake);
    assert(q.feet==floorY && q.x==(worker.digit==1?23:40));
  }

  int first[8]{},down[8]{};
  bool scratch=false,blink=false,pace=false;
  for(int t=0;t<end;t+=50){
    for(int i=0;i<p.count;++i){
      const auto& j=p.crew[i];
      auto q=p.pose(j,t);
      assert(original.pose(j,t).gesture==Gesture::Still);
      if(q.feet<floorY && !first[i])first[i]=t;
      if(t>=turn && q.feet>j.feet() && !down[i])down[i]=t;
      if(q.gesture==Gesture::Scratch){
        scratch=true;
        assert(!p.stock(i,t) && !q.step && q.feet==j.feet());
      }
      if(q.gesture==Gesture::Blink)blink=true;
    }
    const auto& task=p.moves[p.front[1]];
    auto runner=p.porter(task,t);
    if(t>=p.begin && t<relay.stop && runner.x!=giver.x()-queueGap)pace=true;
  }
  assert(scratch && blink && pace);
  assert(abs(first[0]-first[2])>=200 && abs(down[0]-down[2])>=200);
  assert(first[0]<first[1] && first[2]<first[3] && first[4]<first[5]);
  assert(down[0]>down[1] && down[2]>down[3] && down[4]>down[5]);
  puts("Staggered ascent and exit, early receiver, idle gestures and street pacing OK");
}

static View crossing(int minute,int day){
  int next=(minute+1)%1440;
  View v;
  v.phase=0;
  v.before={minute/60,minute%60,59,day,3,2};
  v.after={next/60,next%60,0,day+(next==0),3,2+(next==0)};
  return v;
}

static void routes(){
  int used[4]{};
  for(int m=0;m<1440;++m){
    View v=crossing(m,14);
    Plan p(v);
    v.lively=false;
    Plan old(v);
    const auto& lead=p.crew[0];
    bool onlyMinutes=m%60!=59;
    if(onlyMinutes)++used[int(lead.leftIn)*2+int(lead.leftOut)];
    for(int i=0;i<p.count;++i){
      const auto& j=p.crew[i];
      assert(!old.crew[i].leftIn && !old.crew[i].leftOut);
      if(!onlyMinutes)assert(!j.leftIn && !j.leftOut);
      else {
        assert(j.leftIn==lead.leftIn && j.leftOut==lead.leftOut);
        assert((p.pose(j,0).x<0)==j.leftIn);
        assert((p.pose(j,end).x<0)==j.leftOut);
      }
      auto before=p.pose(j,turn-1),after=p.pose(j,turn);
      assert(before.x==after.x && before.feet==after.feet);
    }
    for(int i=0;i<p.total;++i){
      const auto& task=p.moves[i];
      if(task.porter<0)continue;
      auto before=p.porter(task,turn-1),after=p.porter(task,turn);
      assert(abs(before.x-after.x)<=1 && before.feet==after.feet);
      if(onlyMinutes){
        assert((p.porter(task,0).x<0)==lead.leftIn);
        assert((p.porter(task,end).x<0)==lead.leftOut);
      }
    }
  }
  for(int n:used)assert(n>200);
  printf("Minute-only entrances/exits RR=%d RL=%d LR=%d LL=%d. Clock changes keep their two teams.\n",
         used[0],used[1],used[2],used[3]);
}

static void timing(){
  int changes=0;
  for(int m=0;m<1440;++m){
    View v=crossing(m,14);
    Plan p(v),tomorrow(crossing(m,15));
    for(int i=0;i<p.count;++i){
      const auto& j=p.crew[i];
      auto at=p.wait(j);
      assert(at.since<=p.begin-50 && at.until>=turn+200);
      assert(p.pose(j,at.since).feet==j.feet());
      assert(p.pose(j,at.until).feet==j.feet());
      assert(p.pose(j,at.since-1).feet>j.feet());
      assert(p.pose(j,at.until+1).feet>j.feet());
      auto next=tomorrow.wait(tomorrow.crew[i]);
      if(i==0 && (at.since!=next.since || at.until!=next.until))++changes;
    }
    for(int i=0;i<p.total;++i){
      const auto& task=p.moves[i];
      assert(task.stop<=turn && task.stop-task.start>=450);
      for(int t:{int(task.start),(task.start+task.stop)/2,task.stop-1}){
        for(int who:{task.giver,task.taker})
          assert(p.pose(p.crew[who],t).gesture==Gesture::Still);
        if(task.porter>=0){
          auto q=p.porter(task,t);
          assert(q.x==p.crew[task.giver].x() && q.gesture==Gesture::Still);
        }
      }
    }
  }
  assert(changes>1400);
  puts("Lively arrival, departure, handoff and day-to-day variation checked for 1440 transitions");
}

#ifdef CREW_REFERENCE
static void compare(){
  Canvas a;
  reference_clock::Canvas b;
  int frames=0;
  auto same=[&](View& v,reference_clock::View& ref){
    v.lively=false;
    a.draw(v);
    b.draw(ref);
    assert(!std::memcmp(a.pixels,b.pixels,sizeof(a.pixels)));
    ++frames;
  };
  for(int ms=0;ms<demoLength;ms+=50){
    View v;demo(v,ms);
    reference_clock::View ref;reference_clock::demo(ref,ms);
    same(v,ref);
  }
  for(int m=0;m<1440;++m){
    View v=crossing(m,14);
    reference_clock::View ref;
    for(int t=0;t<end;t+=50){
      v.phase=t;
      v.live=t<turn?v.before:v.after;
      v.live.second=(arrive+t)/1000%60;
      v.townMs=m*60000+t;
      auto clock=[](const Clock& c){
        return reference_clock::Clock{c.hour,c.minute,c.second,c.day,c.month,c.dow};
      };
      ref.before=clock(v.before);ref.after=clock(v.after);ref.live=clock(v.live);
      ref.phase=t;ref.townMs=v.townMs;
      same(v,ref);
    }
  }
  printf("Original mode identical to archived rendering in %d full frames\n",frames);
}
#endif

int main(){
  preview();
  routes();
  timing();
#ifdef CREW_REFERENCE
  compare();
#endif
}
