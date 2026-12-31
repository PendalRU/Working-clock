#include "Crew64.hpp"
#include <cassert>
#include <cstdio>
#include <cstring>

using namespace crew;

// Each worker has a recognizable helmet even when the colour lookup table
// is at its dimmest. No prop can remain visible during a pickup.
static void sprites(){
  const auto dark=brightness(.1f);
  for(int n=0;n<4;++n){
    for(int k=0;k<n;++k)assert(dark.apply(hats[n].brim)!=dark.apply(hats[k].brim));
    for(int face:{-1,1})for(bool rain:{false,true}){
      Canvas plain;
      plain.worker(31,28,face,0,true,true,Gesture::Still,rain,Persona(n));
      for(int age=0;age<970;age+=50){
        const auto gesture=Plan::signature(Persona(n),age);
        Canvas active,carrying;
        carrying.worker(31,28,face,0,true,true,gesture,rain,Persona(n));
        assert(!std::memcmp(plain.pixels,carrying.pixels,sizeof(plain.pixels)));
        active.worker(31,28,face,0,true,false,gesture,rain,Persona(n));
        for(int i=0;i<4096;++i)if(active.pixels[i])
          assert(abs(i%64-31)<=3 && i/64>=17 && i/64<=28);
        assert(active.pixels[64*(21+(gesture==Gesture::Nap))+31]==hats[n].brim);
      }
    }
  }
}

int main(){
  sprites();
  int gestures[4]{};
  for(int minute=0;minute<1440;++minute){
    View v;v.phase=0;
    v.before={minute/60,minute%60,59,28,12,1};
    v.after={(minute+1)%1440/60,(minute+1)%60,0,28,12,1};
    Plan lively(v);
    v.performers=true;
    Plan dancers(v);
    v.performers=v.lively=false;
    Plan classic(v);
    for(int d=0;d<4;++d){
      unsigned team=0;
      for(int who:{2*d,2*d+1,8+2*d,9+2*d}){
        assert(classic.persona(who)==Persona::Builder && dancers.persona(who)==Persona::Builder);
        team|=1u<<unsigned(lively.persona(who));
      }
      assert(team==15);
    }
    for(int t=0;t<end;t+=50){
      auto check=[&](int who,const Pose& p,bool occupied){
        if(p.gesture==Gesture::Still || p.gesture==Gesture::Blink)return;
        assert(!occupied && !p.step);
        const Persona person=lively.persona(who);
        switch(p.gesture){
          case Gesture::Scratch: assert(person==Persona::Builder);break;
          case Gesture::Sip: assert(person==Persona::Coffee);break;
          case Gesture::Nap: assert(person==Persona::Sleepy);break;
          case Gesture::Wave: assert(person==Persona::Chief);break;
          default:return;
        }
        ++gestures[unsigned(person)];
      };
      for(int i=0;i<lively.count;++i){
        const auto& j=lively.crew[i];
        bool occupied=lively.stock(i,t);
        for(int k=0;k<lively.total;++k){
          const auto& task=lively.moves[k];
          if(t<task.start || t>=task.stop)continue;
          if(task.giver==i || task.taker==i || (task.porter>=0 && j.digit==task.digit && j.level))
            occupied=true;
        }
        check(2*j.digit+j.level,lively.pose(j,t),occupied);
      }
      for(int i=0;i<lively.total;++i){
        const auto& move=lively.moves[i];
        if(move.porter>=0)check(Plan::porterId(move),lively.porter(move,t),
                               move.supply()?t<move.stop:t>=move.start);
      }
    }
  }
  for(int count:gestures)assert(count>1000);
  printf("Distinct helmets and safe idle poses over 1440 changes. Scratch %d, sip %d, nap %d, wave %d frames.\n",
         gestures[0],gestures[1],gestures[2],gestures[3]);
}
