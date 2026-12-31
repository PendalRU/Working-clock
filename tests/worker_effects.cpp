#include "Crew64.hpp"
#include <cassert>
#include <cstdio>
#include <cstring>

using namespace crew;

static void walking(){
  for(int n=0;n<4;++n){
    const Persona person=Persona(n);
    const int span=n%2?3:4;
    for(int x=-15;x<=78;++x)for(int face:{-1,1}){
      Footfall stride(x,face,person);
      assert(stride.phase>=0 && stride.phase<2*span);
      assert(Footfall(x+face,face,person).phase==(stride.phase+1)%(2*span));
      for(bool front:{false,true}){
        const auto foot=stride.foot(front);
        const int phase=(stride.phase+(front?0:span))%(2*span);
        assert(foot.lift==int(phase>span));
        if(!foot.lift)assert(foot.heel+phase==span/2);
      }
    }
    for(int t=0;t<2*span;++t)for(bool load:{false,true}){
      // Mirror at x=24. The 48-pixel separation spans whole cycles of
      // both walks. Varying the legacy beat must leave the poses identical.
      int x=24-3*n+t,u=48-x;
      Canvas a,b;
      auto pose=[&](Canvas& c,int col,int face,int beat){
        if(load)c.segment(col,floorY-11,false,frost);
        c.worker(col,floorY,face,beat,false,load,Gesture::Still,false,person,{},true);
        if(load)c.overhead({col,floorY,face,beat,false});
      };
      pose(a,x,1,0);pose(b,u,-1,1);
      for(int y=floorY-12;y<=floorY;++y)for(int dx=-6;dx<=6;++dx)
        assert(a.pixels[64*y+x+dx]==b.pixels[64*y+u-dx]);
      assert(a.pixels[(floorY-9)*64+x+(n%2)+1]==hats[n].crown);
      assert(a.pixels[(floorY-9)*64+x+(n%2)+2]!=hats[n].crown);
      for(bool front:{false,true}){
        auto f=Footfall(x,1,person).foot(front);
        if(f.lift)continue;
        int at=64*floorY+x+f.heel;
        assert(a.pixels[at]==(front?0x94acbf:0x627f9d));
        assert(a.pixels[at+1]==(front?0xd4e7ef:0x92adbf));
      }
      if(load)for(int side:{-1,1})
        assert(a.pixels[64*(floorY-10)+x+side*3]==0xfff2d3);
    }
  }
  puts("Natural and short steps: contact, mirror, helmet offset, cargo and neutral beats OK");
}

static void sprites(){
  const auto night=brightness(.1f);
  for(int face:{-1,1})for(int wind:{-1,1})for(bool load:{false,true})for(int step:{-1,0,1}){
    Pose p{32,floorY,face,step,false};
    WalkGear g{wind*(load?1:2),4};
    Canvas beam;
    for(auto& c:beam.pixels)c=0x2357ab;
    beam.torchBeam(p,g,load);
    int lit=0;
    const int lens=g.lensX(32,face,load);
    for(int i=0;i<4096;++i){
      Ink color=beam.pixels[i];
      if(color==0x2357ab)continue;
      assert((i%64-lens)*face>0 && i/64<=floorY && i/64>=floorY-8);
      assert(color>>16>=0x23 && ((color>>8)&255)>=0x57 && (color&255)>=0xab);
      lit+=night.apply(color)!=night.apply(0x2357ab);
    }
    assert(lit>=12);
    Canvas base,active;
    base.worker(p.x,p.feet,face,step,false,load);
    active.worker(p.x,p.feet,face,step,false,load,Gesture::Still,false,Persona::Builder,g);
    if(load){
      base.overhead(p);
      active.overhead(p);
      for(int s:{-1,1})assert(active.pixels[(floorY-10)*64+p.x+s*3]==0xfff2d3);
      for(int dx=-3;dx<=3;++dx)assert(active.pixels[(floorY-4)*64+p.x+dx]);
    }
    assert(active.pixels[(WalkGear::lensY(load)-1)*64+lens]==0xfff3a5);
    assert(active.pixels[WalkGear::lensY(load)*64+lens]==0xfff3a5);
    assert(active.pixels[(floorY-9)*64+p.x+g.lean+wind]==hats[0].crown);
    for(int i=64*(floorY-1);i<4096;++i)assert(base.pixels[i]==active.pixels[i]);
  }
}

int main(){
  walking();
  sprites();
  int incoming=0,outgoing=0,neutral=0,porters=0;
  for(int m:{0,1,2,3,4,5,6,7,8,9,29,39,49,59})for(int style:{0,1,2}){
    View v;
    v.lively=style!=0;
    v.performers=style==2;
    v.live=v.before={20,m,59,30,12,3};
    v.after={20+(m==59),(m+1)%60,0,30,12,3};
    v.phase=0;
    Plan plan(v);
    for(int t=0;t<end;t+=41){
      v.phase=t;
      for(int i=0;i<plan.count;++i){
        const auto& job=plan.crew[i];
        auto pose=plan.pose(job,t);
        if(pose.climbing || pose.dancing || !style)assert(!pose.walking);
        if(style==1 && t<job.footAt[0] && pose.x>=0 && pose.x<64){
          assert(pose.walking);
          if(!pose.step)++neutral;
        }
      }
      for(int i=0;i<plan.total;++i){
        const auto& task=plan.moves[i];
        if(task.porter<0)continue;
        auto pose=plan.porter(task,t);
        if(!style || pose.dancing)assert(!pose.walking);
        if(style==1 && t<plan.queue[task.digit].footAt[0] && pose.x>=0 && pose.x<64){
          assert(pose.walking);
          ++porters;
        }
      }
      Canvas plain;
      plain.crewScene(plan,v);
      for(int direction:{-1,1}){
        View w=v;
        w.gust=direction;
        w.lanterns=true;
        Canvas active;
        active.crewScene(plan,w);
        bool same=std::memcmp(plain.pixels,active.pixels,sizeof(plain.pixels))==0;
        if(style!=1 || t==0 || t==turn)assert(same);
        if(same)continue;
        (t<turn?incoming:outgoing)++;
        for(int i=0;i<4096;++i){
          Ink a=plain.pixels[i],b=active.pixels[i];
          if(a==b)continue;
          assert(i/64>=floorY-9 && i/64<=floorY);
          for(auto color:{v.hour,v.minute})
            assert(a!=color && a!=Canvas::bevel(color,30) && a!=Canvas::bevel(color,-30));
        }
      }
    }
  }
  assert(incoming>500 && outgoing>500 && neutral>0 && porters>0);
  printf("Wind and torches in %d arrival and %d departure frames. Loads, boots, Classic and dancers intact.\n",
         incoming,outgoing);
}
