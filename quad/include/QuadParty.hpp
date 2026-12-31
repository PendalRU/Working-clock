#pragma once
#include "Dial.hpp"
#include "Extras.hpp"

namespace pixel {

// A seat represents the same person on the pavement and on the ladder.
// Once assigned, keep the taped lift and hand-to-hand exchange intact.
// Only the two walks outside that lift may be replaced by a crew member's route.
struct Party {
  struct Seat {
    int pos=0; // 1/40 px. At 25 px/s one millisecond adds one unit.
    int face=1;
    bool visible=false,busy=false;
    int x()const{return (pos+10020)/40-250;}
    void walkTo(int dest,int elapsed){
      const int delta=dest*40-pos;
      if(delta)face=delta>0?1:-1;
      pos+=std::clamp(delta,-elapsed,elapsed);
    }
  };
  struct Job {
    int8_t part=-1,pair=0;
    int16_t start=0,gateAt=0,release=0;
    bool done=false;
  };
  Seat seats[4]{};
  Job jobs[4]{};
  bool ready=false,assigned=false,coffeeCrew=false;
  uint32_t last=0,start=0,lastMusic=0;
  int previous=-1000;
  uint32_t signature=0;

  void reset(){*this=Party{};}
  bool onBreak()const{return coffeeCrew;}
  bool active()const{
    for(auto &s:seats)if(s.visible||s.busy)return true;
    return false;
  }
  bool full()const{
    for(int i=0;i<4;i++)if(!seats[i].visible||seats[i].pos!=dial::danceHome[i]*40)return false;
    return true;
  }
  static Job itinerary(const dial::Play &part,int k,int pair,int home){
    using namespace dial;
    const auto *legs=part.tape->walks+2*pair;
    int pickup=part.dx+legs[0].x;
    int delivery=part.dx+legs[1].x;
    int arrive=legs[0].frame;
    int leave=legs[1].frame;
    if(legs[0].radius){
      int supply=gate(gateSide(home));
      arrive-=walkFrames(pickup,supply)+1;
      pickup=supply;
    }
    if(legs[1].radius)leave+=walkFrames(delivery,gate(gateSide(delivery)));
    return {int8_t(k),int8_t(pair),int16_t(arrive-walkFrames(home,pickup)),
            int16_t(arrive),int16_t(leave),false};
  }

  void book(dial::Work &plan,int frame){
    // Prefer a short direct trip to the required tool or segment. Do not
    // replace someone who already entered the visible part of the street.
    for(int step=0;step<4;++step){
      int score=10000,owner=-1;
      Job best;
      for(int k=0;k<plan.count;++k){
        const auto &part=plan.parts[k];
        for(auto walk=part.tape->walks;walk->side;walk+=2){
          const int pair=int(walk-part.tape->walks)/2;
          if(part.cast&(1u<<pair))continue;
          int base=part.dx+walk->x;
          int longest=std::max(base,159-base)+23;
          if(frame>walk->frame-dial::walkFrames(0,longest)-(walk->radius?34:0))continue;
          for(int i=0;i<4;++i){
            // Ensemble scenes reuse hats across the city. Preserve the full
            // ensemble's identities and only adopt one role per hat.
            if(jobs[i].part>=0||(part.full&&walk->hat!=i))continue;
            int home=dial::danceHome[i];
            Job j=itinerary(part,k,pair,home);
            if(j.start<frame||j.release>518)continue;
            int cost=walk->frame-j.start+std::abs(home-(part.dx+walk[1].x))/2;
            if(cost<score){score=cost;owner=i;best=j;}
          }
        }
      }
      if(owner<0)break;
      jobs[owner]=best;
      plan.parts[best.part].cast|=1u<<best.pair;
    }
    assigned=true;
  }

  void prepare(Panel &p,dial::Work &plan,uint32_t now,bool playing,bool coffee=false){
    using namespace dial;
    const int elapsed=ready?std::min<uint32_t>(250u,now-last):0;
    last=now;
    if(playing||coffee){
      // Music can pick up the same people while they are on a break.
      // Ending the request leaves the break latched until the crew exits.
      const bool resting=coffee&&!playing;
      if(!ready||coffeeCrew!=resting){start=now;ready=true;}
      coffeeCrew=resting;
      if(playing)lastMusic=now;
    }
    if(!ready)return;
    const bool stay=coffee||playing||(!coffeeCrew&&now-lastMusic<350);
    uint32_t id=plan.count;
    for(int k=0;k<plan.count;++k){
      auto &part=plan.parts[k];part.clearCast();
      id=id*251+unsigned(part.tape-models::clips)*4+part.digit;
    }
    const int frame=plan.count?plan.parts[0].frame:-1000;
    if(frame<previous||signature!=id){
      for(auto &j:jobs)j=Job{};
      assigned=false;
    }
    signature=id;previous=frame;
    if(plan.count&&!assigned&&frame<240&&(stay||coffeeCrew)&&full())book(plan,frame);
    // The work tape opens well before the first walk. Let the idle crew
    // finish their break alongside their mates until someone heads out.
    int firstWalk=1000;
    if(coffeeCrew&&assigned)
      for(const auto &job:jobs)if(job.part>=0)firstWalk=std::min(firstWalk,int(job.start));
    for(int i=0;i<4;++i){
      auto &s=seats[i];
      auto &j=jobs[i];
      int home=danceHome[i];
      bool returning=false;
      s.busy=false;
      if(j.part>=0){
        auto &part=plan.parts[j.part];
        const auto *walk=part.tape->walks+2*j.pair;
        int base=part.dx+walk->x;
        int earliest=walk->frame-walkFrames(0,std::max(base,159-base)+23)-(walk->radius?34:0);
        if(!stay&&!coffeeCrew&&!j.done&&frame<j.start&&frame<=earliest){
          // A stop before dispatch can safely release the role to the
          // ordinary crew. Never abandon a load or an occupied ladder.
          j=Job{};
        }else{
          part.cast|=1u<<j.pair;
          part.hatMap[int(walk->hat)]=i;
          if(!j.done&&frame<j.start)continue;
          if(!j.done&&frame<j.gateAt){
            int target=walk->radius?gate(gateSide(home)):base;
            s.face=target>home?1:-1;
            s.pos=target*40-s.face*(j.gateAt-frame)*50;
            continue;
          }
          if(!j.done&&frame<=j.release){
            // The original loaded walk, climbing pose or handshake is
            // now the sole visible representation of this worker.
            s.busy=true;
            continue;
          }
          if(!j.done){
            const int end=part.dx+walk[1].x;
            s.pos=40*(walk[1].radius?gate(gateSide(end)):end);
            returning=true;
            j.done=true;
          }
        }
      }
      if(j.part<0&&firstWalk!=1000&&frame<firstWalk+3*i)continue;
      if(!s.visible){
        if(!stay)continue;
        s.visible=true;
        // Longer routes lead. Both workers keep the same walking speed
        // without sharing one silhouette at the edge of the display.
        constexpr int entrance[]={-36,-9,171,198};
        s.pos=entrance[i]*40;
      }
      if(!stay&&(s.pos<=-10*40||s.pos>=169*40)){s.visible=false;continue;}
      int target=stay?home:(s.pos<3200?-10:169);
      s.walkTo(target,returning?std::max(0,frame-j.release)*50:elapsed);
      if(!stay&&s.pos==target*40)s.visible=false;
    }
    if(!active()&&!stay){
      // Keep suppressing the ordinary walks until this tape closes. An
      // unclaimed original route could otherwise reappear from a far gate.
      if(!coffeeCrew||!assigned)reset();
      return;
    }
    if(coffeeCrew)return;
    uint32_t age=now-start;
    float fade=street::ease(age/650.f)*(playing?1.f:1.f-street::ease((now-lastMusic)/950.f));
    if(fade>0)street::spotlights(p,age,fade);
  }

  void paint(Panel &p,const dial::Work &)const{
    // Use the eight-beat loop from the native 20 fps artwork. Entrances
    // and exits are spatial walks, independent of the current musical beat.
    using namespace extra_art;
    const unsigned frame=starts[6]+149+((last-start)%4800)/50;
    for(int i=0;i<4;++i){
      const auto &s=seats[i];
      if(!s.visible||s.busy)continue;
      int x=s.x();
      if(s.pos==dial::danceHome[i]*40){
        if(coffeeCrew){
          // Reuse only the four settled poses. The original break clip
          // has different home positions and its own scripted exit.
          constexpr int restHome[]={26,53,106,133};
          constexpr int begin[]={58,55,55,54},length[]={60,70,40,72};
          const unsigned poseFrame=starts[3]+begin[i]+((last-start)/50)%length[i];
          const auto &a=actors[offsets[poseFrame]+i];
          street::stamp(p,a.pose,a.x+x-restHome[i],a.y);
        }
        else if(last-lastMusic>=350)dial::person(p,x,115,i<2?1:-1,i,24,0,0);
        else{
          const auto &a=actors[offsets[frame]+i];
          street::stamp(p,a.pose,a.x,a.y);
        }
      }else{
        dial::person(p,x,115,s.face,i,dial::stride(x,s.face,i,p.style.lively),0,0);
      }
    }
  }
};
} // namespace pixel
