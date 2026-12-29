#pragma once
#include <stdint.h>
#include <math.h>
#include <stdio.h>
#include <initializer_list>
#include <stdlib.h>
#include "Segments.hpp"
#include "Moon.hpp"

// All coordinates, artwork and scheduling are native to this 64 x 64 panel.
// The seven-segment masks, face formatting and diff come from SegmentCrew.
namespace crew {
using Ink = uint32_t;
inline float rgb[2][3] = {{.72f,.94f,1.f},{1.f,.72f,.22f}};
constexpr Ink frost=0xb8efff, honey=0xffb838;
constexpr int floorY=55, early=3500, arrive=52000-early, turn=60000-arrive, end=turn+4350;
constexpr int digitX[4]={1,16,35,50};
inline constexpr uint8_t skylineHeights[16]={5,9,6,3,7,5,11,6,4,8,6,3,6,10,5,7};
constexpr int offX[7]={6,11,11,6,1,1,6};
constexpr int offY[7]={15,21,33,39,33,21,27};
constexpr bool vertical(int i) {return i>=0 && i!=0 && i!=3 && i!=6;}

inline Ink shade(Ink c,int n) {
  return ((((c>>16)*n)>>8)<<16) | (((((c>>8)&255)*n)>>8)<<8) | (((c&255)*n)>>8);
}
inline Ink tint(int i) {
  return (Ink(255*rgb[i][0]+0.5f)<<16)|(Ink(255*rgb[i][1]+0.5f)<<8)|Ink(255*rgb[i][2]+0.5f);
}
inline float progress(int t,int a,int b) {
  if(t<=a) return 0;
  if(t>=b) return 1;
  return float(t-a)/(b-a);
}
inline float ease(float p){return p*p*(3.f-2.f*p);}
inline int mix(int a,int b,float p){return a+int(lroundf((b-a)*p));}
struct Clock {
  int hour=0,minute=0,second=0,day=1,month=1,dow=0;
};
struct View {
  Clock live, before, after;
  int phase=-1;  // 0..end-1 around a minute boundary, or -1 outside it
  uint32_t townMs=0;
  float moon=-1.f;
  bool demo=false, showSeconds=true;
  Ink hour=frost, minute=honey;
  bool lively=true, rainGear=false, performers=false;
};

// Rebuild the plan from time rather than frame advances. A missed frame, NTP
// correction or DST jump cannot strand a worker or leave stale digits.
// A ladder has one worker per active level. Large changes also get a line
// of porters at street level. A porter owns one specific bar for the trip.
constexpr int upperMask=(1<<scene::A)|(1<<scene::B)|(1<<scene::F)|(1<<scene::G);
constexpr int lowerMask=127^upperMask;
constexpr int tier(int slot){return (upperMask&(1<<slot))?0:1;}
constexpr int pickup=4850, rush=3450, spacing=22, queueGap=13;
struct Climber {
  int8_t digit=0,level=0,rank=0;
  bool high=false,leftIn=false,leftOut=false;
  int8_t exitRank=0;
  int x() const {return digitX[digit]+6;}
  int feet() const {return (level?45:28)-(high?4:0);}
  int side(bool out=false) const {return digit<2 || (out?leftOut:leftIn)?1:-1;}
  int gate(bool out=false) const {return side(out)>0?-8:71;}
  int order(bool out=false) const {return out?exitRank:rank;}
  int walk(bool out=false) const {return abs(x()-gate(out))+order(out)*spacing;}
};
struct Move {
  int8_t digit,other,src,dst,giver,taker,porter;
  int16_t start,stop;
  // Descend carrying the single piece, meet on the street below the
  // colon, then the receiving worker climbs back with it.
  static float descent(float u) {
    return fminf(1.f,fmaxf(0.f,(fminf(u,1.f-u)-.09f)/.18f));
  }
  static float street(float u){
    return fminf(1.f,fmaxf(0.f,(fminf(u,1.f-u)-.27f)/.13f));
  }
  bool across() const {return digit!=other;}
  bool pass() const {return !across() && giver!=taker;}
  bool supply() const {return src<0;}
  bool spare() const {return src<0 || dst<0;}
  float fraction(int t) const {return progress(t,start,stop);}
  // Run the same relay in reverse when taking a piece away.
  float delivery(int t) const {return supply()?fraction(t):1.f-fraction(t);}
  static float approach(float u) {
    float p=(fminf(u,1.f-u)-.20f)/.22f;
    return ease(fminf(1.f,fmaxf(0.f,p)));
  }
  int side() const {
    int slot=(vertical(src) || dst<0)?src:dst;
    return offX[slot]<6?-1:1;
  }
};
enum class Gesture : uint8_t { Still, Blink, Elbow, Brim, Scratch };
struct Pose {
  int x,feet,face,step;
  bool climbing;
  Gesture gesture=Gesture::Still;
  bool dancing=false;   // Draw this person only in the dance layer.
  bool emptyTrip=false; // Legs between the dance floor and the supply gate.
};

// A short hesitation along a path. Distance and arrival time are inverses,
// so an idle gesture can finish before the next step even after a frame skip.
struct Pace {
  int start,duration,pivot,hold;
  int distance(int ms,int span) const {
    int u=ms-start;
    if(u<=0)return 0;
    if(u>pivot)u-=u-pivot<hold?u-pivot:hold;
    return u>=duration?span:u*span/duration;
  }
  int at(int length,int span) const {
    int u=(length*duration+span-1)/span;
    return start+u+(u>pivot?hold:0);
  }
};

struct Rest {
  int since,until;
  void busy(int t,int a,int b){
    if(t<a){if(a<until)until=a;}
    else if(t>=b){if(b>since)since=b;}
    else since=until;
  }
};

struct Plan {
  Climber crew[8]{};
  Move moves[28]{};
  int count=0,total=0,span=0,begin=early+pickup,bridges=0;
  int8_t workers[4][2]{},helpers[4]{};
  int8_t front[4]{},back[4]{};
  scene::Face from{},to{};
  // Stable throughout one transition, including the instant the date flips.
  bool lively;
  uint32_t seed=0;
  // 0..7 are climbers, 8..15 are the two possible porters per ladder.
  // Zero means an extra worker, otherwise the value is dancer index + 1.
  uint8_t owner[16]{};
  bool concert=false,outerPickup=false;
  static int porterId(const Move& m){return 8+2*m.digit+m.porter;}
  static int home(int i){return digitX[i]+6;}
  void cast(){
    int free=15;
    auto assign=[&](int role,int i){
      if(free&(1<<i)){owner[role]=i+1;free&=~(1<<i);}
    };
    // Keep each dancer next to the correct ladder on a change of hour.
    // For just the minutes, fill from the right so the rest can dance
    // undisturbed on the left. The upper worker always goes first.
    if(line[0]){
      for(int i=0;i<count;++i)assign(i,crew[i].digit);
      for(int i=0;i<count;++i)if(!owner[i] && crew[i].digit==1)assign(i,0);
    }
    auto closest=[&](int role,int d){
      if(owner[role])return;
      for(int delta=0;delta<4;++delta)for(int s:{-1,1}){
        int i=d+s*delta;
        if(i>=0 && i<4 && (free&(1<<i))){assign(role,i);return;}
      }
    };
    if(!line[0] && line[1]==4 && !helpers[2]){
      // The outside dancer takes a single bar to the left depot, while
      // the inside dancer steps to the far side of the ladder to wait.
      outerPickup=true;
      assign(workers[2][0],0);
      assign(workers[2][1],1);
    }
    if(line[0] && (free&1) && line[1]==4)assign(workers[2][1],0);
    if(line[0] && crew[0].digit==1 && (stock(0,0) || stock(0,turn)) &&
       (line[0]==1 || (!stock(1,0) && !stock(1,turn)))){
      // The outside worker collects the bar, the next waits by the rail.
      outerPickup=true;
      for(int i=0;i<count;++i)if(owner[i]==1)owner[i]=2;
      owner[0]=1;
    }
    for(int d=3;d>=0;--d)for(int i=0;i<count;++i)
      if(crew[i].digit==d)closest(i,d);
    for(int d=3;d>=0;--d)for(int j=0;j<helpers[d];++j)
      closest(8+2*d+j,d);
  }
  // Trace the route from the stage to the work site. Tracing it in reverse
  // on the way down also takes a removed bar back to the depot. A load
  // changes hands offscreen, never at the foot of the ladder.
  Pose journey(int role,int t,int dest,int feet,int tierNo,bool loaded) const {
    bool out=t>=turn;
    int length=out?end-turn:begin, elapsed=out?end-1-t:t;
    int i=owner[role]-1;
    bool ground=tierNo>=2;
    int digit=ground?(role-8)/2:crew[role].digit;
    bool joined=!line[0] && line[1]>=4;
    int gate=(i>=0?i<2:digit<2)?-8:71;
    if(joined && ground && digit==2)gate=-8;
    if(ground && i==1 && digit==3 && helpers[3]==1)gate=71;
    if(i<0)gate=gate<0?-15:78;
    int start=i<0?gate:home(i);
    // Let the outer team clear the road before the inner crew reaches
    // its ladder. Porters enter last, keeping a common pace in the queue.
    int advance=joined && digit==3?1230:0;
    if(line[0] && digit==3){
      advance=tierNo==0 && !bridges && !out?2410:(out || bridges?1400:1110);
    }
    if(line[0] && digit==1 && line[0]==1 && !loaded && !outerPickup)advance=1680;
    if(line[0] && digit==1 && tierNo==1 && i<0)advance=-195;
    if(line[0] && digit==0 && tierNo==0){
      int inner=workers[1][0];
      advance=!loaded?410:stock(inner,t)?0:155;
    }
    if(line[0] && digit==2 && tierNo==1 && i<0 && !out && !bridges)advance=-330;
    int climb=ground?0:tierNo==0?1630:770;
    int finish=length-(ground?65:tierNo==0?620:535)-advance;
    if(!ground)finish-=int(variation(role+231)%41);
    int floorAt=finish-climb;
    int distance=abs(start-dest);
    int depart=floorAt-(distance*32+(ground?0:145));
    int from=start;
    auto walk=[&](int a,int b,int x,int y,bool empty){
      int face=(b>a?1:-1)*(out?-1:1);
      int pos=mix(a,b,progress(elapsed,x,y));
      return Pose{pos,floorY,face,a==b?0:stride(t,role),false,Gesture::Still,false,empty};
    };
    if(outerPickup && !line[0] && digit==2 && tierNo==1 && elapsed<floorAt){
      int slide=length-3530;
      if(elapsed<slide)return {start,floorY,1,0,false,Gesture::Still,true,true};
      if(elapsed<length-1820)return walk(start,49,slide,length-2310,false);
      return walk(49,dest,length-1820,floorAt,false);
    }
    if(outerPickup && line[0] && i==1 && elapsed<floorAt){
      int slide=length>4100?length-3970:40;
      if(elapsed<slide)return {start,floorY,1,0,false,Gesture::Still,true,true};
      if(elapsed<length-1840)return walk(start,31,slide,length-3450,false);
      return walk(31,dest,length-1840,floorAt,false);
    }
    if(i<0){
      // A fifth or later worker arrives from the edge on the same
      // timetable, after the dancer on the top rung has gone up.
      depart=floorAt-distance*32;
      if(elapsed<depart)return {start,floorY,gate<0?1:-1,0,false};
    } else if(loaded){
      // Neighbours walk off together, then return one at a time. Both
      // sides of the street have a depot, just beyond the last pixel.
      int away=abs(start-gate),back=abs(dest-gate);
      int returnAt=floorAt-32*back;
      int collect=returnAt-180;
      int march=length-(digit==3 && helpers[3]==1?4600:
                         joined && digit==2?5020:
                         line[0] && digit<=1?4520:3780);
      if(march<100)march=100;
      depart=march;
      if(depart>collect-away*29)depart=collect-away*29;
      if(depart<50)depart=50;
      if(elapsed<depart)return {start,floorY,i<2?1:-1,0,false,Gesture::Still,true,true};
      if(elapsed<returnAt){
        int speed=digit==3 && helpers[3]==1?25:
                 (joined && digit==2 && out)?10:
                 (line[0] && digit==1 && out)?24:32;
        if(collect>depart+away*speed)collect=depart+away*speed;
        return walk(start,gate,depart,collect,true);
      }
      from=gate;
      depart=returnAt;
    } else if(elapsed<depart)
      return {start,floorY,i<2?1:-1,0,false,Gesture::Still,true,true};
    if(elapsed<floorAt)return walk(from,dest,depart,floorAt,false);
    int height=mix(floorY,feet,progress(elapsed,floorAt,finish));
    int face=(from<dest?1:-1)*(out?-1:1);
    return {dest,height,face,height!=feet?stride(t,role):0,height<floorY};
  }
  int line[2]{},lastRank=0,exitSpan=0;
  uint32_t variation(uint32_t key) const {
    uint32_t n=seed+key*2654435761u;
    n=(n^(n>>16))*2246822519u;
    n=(n^(n>>13))*3266489917u;
    return n^(n>>16);
  }
  void add(int d,int e,int src,int dst) {
    int a=workers[d][tier(src<0?dst:src)],b=workers[e][tier(dst<0?src:dst)];
    moves[total++]={int8_t(d),int8_t(e),int8_t(src),int8_t(dst),int8_t(a),int8_t(b),-1,0,0};
  }
  void route(int take[4],int give[4]) {
    const auto net=[&](int d){return __builtin_popcount(give[d])-__builtin_popcount(take[d]);};
    // Cross the colon only if the two halves have opposite net needs.
    // Use the bottom level directly, leaving upper workers free. The reverse
    // case is symmetric (for example a backwards adjustment of the clock).
    auto streetLink=[&](int origin,int destination){
      for(int d:{origin,origin==1?0:3})for(int e:{destination,destination==2?3:0}){
        if(net(d)>=0 || net(e)<=0)continue;
        int src=-1,dst=-1,best=10000;
        for(int a:{scene::C,scene::D,scene::E})if(take[d]&(1<<a))
          for(int b:{scene::C,scene::D,scene::E})if(give[e]&(1<<b)){
            int score=abs(offY[a]-offY[b])*2+abs(digitX[d]+offX[a]-digitX[e]-offX[b]);
            if(score<best){best=score;src=a;dst=b;}
          }
        if(src<0)continue;
        add(d,e,src,dst);
        take[d]&=~(1<<src);give[e]&=~(1<<dst);
        return;
      }
    };
    int hours=net(0)+net(1),minutes=net(2)+net(3);
    if(hours<0 && minutes>0)streetLink(1,2);
    if(minutes<0 && hours>0)streetLink(2,1);
    bridges=total;
    for(int d=0;d<4;++d) {
      while(take[d] && give[d]) {
        int src=-1,dst=-1,best=10000;
        for(int a=0;a<7;++a)if(take[d]&(1<<a))
          for(int b=0;b<7;++b)if(give[d]&(1<<b)){
            int score=abs(offY[a]-offY[b])+abs(offX[a]-offX[b])+(tier(a)==tier(b)?50:0);
            if(score<best){best=score;src=a;dst=b;}
          }
        add(d,d,src,dst);
        take[d]&=~(1<<src);give[d]&=~(1<<dst);
      }
      int primary=0;
      for(int k=0;k<7;++k)if((take[d]|give[d])&(1<<k)) {
        add(d,d,take[d]&(1<<k)?k:-1,give[d]&(1<<k)?k:-1);
        int bit=1<<tier(k);
        if(primary&bit)moves[total-1].porter=helpers[d]++;
        primary|=bit;
      }
    }
  }
  // Work in delivery order: two independent primary loads, each extra
  // porter in turn, then socket-to-socket transfers. Reverse on removal.
  int sequence(int d,int start,int stop) {
    int primary[2]={-1,-1},extra[2]={-1,-1},local[4]{},n=0;
    bool reverse=false;
    for(int i=bridges;i<total;++i){
      auto& m=moves[i];if(m.digit!=d)continue;
      int k=crew[m.giver].level;
      if(!m.spare()){local[n++]=i;continue;}
      reverse=!m.supply();
      if(m.porter>=0)extra[k]=i;else primary[k]=i;
    }
    bool loaded=primary[0]>=0 || primary[1]>=0;
    int weight=(loaded?850:0)+(extra[0]>=0?1650:0)+(extra[1]>=0?1000:0)+
      (helpers[d]==2?550:0)+n*1550;
    if(!weight || start==stop)return weight;
    auto at=[&](int tick){return start+(stop-start)*(reverse?weight-tick:tick)/weight;};
    auto book=[&](int index,int a,int b){
      if(index<0)return;
      auto& m=moves[index];
      m.start=at(reverse?b:a);m.stop=at(reverse?a:b);
    };
    for(int i:primary)book(i,0,850);
    // Two independent attachments on the same ladder need not click in
    // unison. Keep the outside edges of the slot and every shared cue.
    if(lively && primary[0]>=0 && primary[1]>=0){
      uint32_t beat=variation(31+d);
      auto& first=moves[primary[beat&1]];
      auto& second=moves[primary[1-(beat&1)]];
      int slack=first.stop-first.start-450;
      int shift=125+int((beat>>8)%145);
      if(shift>slack)shift=slack;
      if(shift>0){first.stop-=shift;second.start+=shift;}
    }
    int clock=loaded?850:0,order=0;
    for(int k=0;k<2;++k)if(extra[k]>=0) {
      if(order)clock+=550;
      auto& m=moves[extra[k]];m.porter=order++;
      int length=k?1000:1650;
      book(extra[k],clock,clock+length);
      if(!m.porter)front[d]=extra[k];
      back[d]=extra[k];clock+=length;
    }
    for(int i=0;i<n;++i){book(local[i],clock,clock+1550);clock+=1550;}
    return weight;
  }
  void schedule() {
    bool linked[4]{},before[4]{},outgoing[4]{};
    for(int i=0;i<bridges;++i) {
      const auto& m=moves[i];linked[m.digit]=linked[m.other]=true;
      before[m.other]=true;
    }
    for(int i=bridges;i<total;++i) {
      const auto& m=moves[i];
      if(m.dst<0)outgoing[m.digit]=true;
      if(m.src<0)before[m.digit]=true;
    }
    int head=0,tail=0;
    for(int d=0;d<4;++d) {
      if(bridges)begin=3950;
      else if(helpers[d])begin=early+rush;
      if(!linked[d])continue;
      if(outgoing[d])before[d]=false;
      int& window=before[d]?head:tail;
      int length=sequence(d,0,0)+(helpers[d]?550:0);
      if(length>window)window=length;
    }
    int weight=head+tail+4200+(bridges && abs(moves[0].digit-moves[0].other)>1?1100:0);
    int left=begin+(turn-begin)*head/weight,right=turn-(turn-begin)*tail/weight;
    for(int i=0;i<bridges;++i){
      auto& m=moves[i];
      m.start=left;
      m.stop=right;
    }
    for(int d=0;d<4;++d) {
      int wait=helpers[d]?450:0;
      if(linked[d])sequence(d,before[d]?begin:right+wait,before[d]?left-wait:turn);
      else {
        // Independent, local jobs have room for a different reaction time.
        int offset=(lively && !helpers[d] && count>2)?int(variation(47+d)%380):0;
        sequence(d,helpers[d]?begin:early+pickup+offset,turn);
      }
    }
  }
  Plan(const View& v):lively(v.lively) {
    from=scene::format(v.before.hour,v.before.minute);
    to=scene::format(v.after.hour,v.after.minute);
    if(v.phase<0)return;
    const auto& c=v.before;
    seed=uint32_t((((c.month*32+c.day)*24+c.hour)*60+c.minute)+1)*16777619u;
    int take[4]{},give[4]{};
    for(int d=0;d<4;++d)if(d<2?v.hour:v.minute) {
      auto delta=scene::diff(from.digits[d],to.digits[d]);
      take[d]=delta.removed;give[d]=delta.added;
      for(int k=0;k<2;++k)if((take[d]|give[d])&(k?lowerMask:upperMask)) {
        workers[d][k]=count;
        crew[count++]={int8_t(d),int8_t(k),0,false};
      }
    }
    route(take,give);schedule();
    for(int i=0;i<count;++i)++line[crew[i].digit/2];
    // For a minutes-only job the entire street is clear. Vary entrance
    // and exit in shuffled blocks of four. Keep a double-porter queue in
    // order on the same road, so no porter jumps across its own ladder.
    if(lively && !line[0]){
      uint32_t block=uint32_t(((c.month*32+c.day)*24+c.hour)*15+c.minute/4)*2654435761u;
      int cue=(int(block>>30)+(block&512?3:1)*(c.minute%4))&3;
      bool enterLeft=cue==1 || cue==2;
      bool leaveLeft=(helpers[2]==2 || helpers[3]==2)?enterLeft:cue>=2;
      for(int i=0;i<count;++i){
        crew[i].leftIn=enterLeft;
        crew[i].leftOut=leaveLeft;
      }
    }
    if(v.performers){
      concert=true;
      cast();
      // Keep the queue of spare bars visible on the inner side.
      for(int i=0;i<count;++i)if(helpers[crew[i].digit]==2)
        crew[i].leftIn=crew[i].leftOut=crew[i].digit>=2;
    }
    // Workers enter in order of distance from their gate. With a different
    // exit gate, the convoy order reverses between ladders, never on one.
    for(bool out:{false,true}){
      int& length=out?exitSpan:span;
      for(int i=0;i<count;++i) {
        auto& a=crew[i];
        a.high=bridges || helpers[a.digit&2] || helpers[(a.digit&2)+1];
        auto& rank=out?a.exitRank:a.rank;
        for(int k=0;k<count;++k) {
          const auto& b=crew[k];
          if(a.side(out)!=b.side(out))continue;
          if((b.x()-a.x())*a.side(out)>0 || (b.digit==a.digit && b.level<a.level))++rank;
        }
        int distance=a.walk(out)+floorY-a.feet();
        if(distance>length)length=distance;
      }
      for(int d=0;d<4;++d) {
        int tail=line[d/2]+helpers[d]-1;
        if(tail>lastRank)lastRank=tail;
        if(!helpers[d])continue;
        int distance=queueLength(d,out);
        if(distance>length)length=distance;
      }
    }
  }
  int queueLength(int d,bool out=false) const {
    const auto& lead=crew[moves[front[d]].giver];
    int length=abs(lead.x()-lead.gate(out))+(helpers[d]-1)*queueGap;
    for(int i=0;i<count;++i)if(crew[i].side(out)==lead.side(out))length+=spacing;
    return length;
  }
  uint8_t mask(int d,int t) const {
    int bits=from.digits[d];
    for(int i=0;i<total;++i){
      const Move& m=moves[i];
      if(m.digit==d && t>=m.start && m.src>=0)bits&=~(1<<m.src);
      if(m.other==d && t>=m.stop && m.dst>=0)bits|=1<<m.dst;
    }
    return uint8_t(bits);
  }
  // Every following worker starts at least 125 ms later on the same
  // approach. A pause is shorter than that margin: no overtaking, even
  // where a full load turns the corner onto a shared ladder. Reverse the
  // path with a fresh rhythm on the way home.
  Pace pace(int d,int rank,bool out) const {
    int start=out?0:(bridges?0:early);
    int window=out?end-turn-200:begin-start-50;
    uint32_t beat=variation(10*(d/2)+rank+(out?64:1));
    int lane=((d/2)^int(variation(out?83:82)&1))?355:0;
    int delay=lane+rank*155+int(beat%31);
    int duration=window-lastRank*155-355-30-120;
    int pivot=duration*(26+int((beat>>5)%50))/100;
    return {start+delay,duration,pivot,int((beat>>12)%121)};
  }
  int travel(int t,int d,int rank) const {
    // The original mode intentionally retains both integer rounding steps.
    if(!lively){
      int delay=bridges?0:early, duration=begin-delay-50;
      int clock=t<turn?t-delay:(end-t)*duration/(end-turn-200);
      if(clock<=0)return 0;
      if(clock>=duration)return span;
      return clock*span/duration;
    }
    bool out=t>=turn;
    return pace(d,rank,out).distance(out?end-t:t,out?exitSpan:span);
  }
  int position(const Climber& j,int t) const {
    int role=workers[j.digit][j.level];
    if(concert){
      if(t>=begin && t<turn)return floorY-j.feet();
      auto p=journey(role,t,j.x(),j.feet(),j.level,stock(role,t)>0);
      if(p.dancing || p.emptyTrip)return -4;
      return floorY-p.feet-abs(j.x()-p.x);
    }
    return travel(t,j.digit,j.order(t>=turn))-j.walk(t>=turn);
  }
  Rest wait(const Climber& j) const {
    int climb=floorY-j.feet();
    return {pace(j.digit,j.rank,false).at(j.walk()+climb,span),
            end-pace(j.digit,j.exitRank,true).at(j.walk(true)+climb,exitSpan)};
  }
  int stride(int t,int who,int classic=150) const {
    if(!lively)return (t/classic)%2?1:-1;
    uint32_t beat=variation(100+who);
    int period=125+int(beat%52);
    int u=(t+int((beat>>8)%310))%(2*period);
    return u%period>period-26?0:(u<period?1:-1);
  }
  // An actor with both hands occupied can look around, but never releases
  // a load to scratch a helmet. Only idle, empty porters pace on the street.
  void idle(Pose& p,int who,int t,Rest gap,bool loaded) const {
    constexpr int length=970;
    if(gap.until-gap.since<length+200)return;
    uint32_t beat=variation(140+who);
    int room=gap.until-gap.since-length-200;
    int start=gap.since+100+int(beat%unsigned(room<850?room+1:851));
    int period=2240+int((beat>>10)%800);
    if(t<start)return;
    int index=(t-start)/period,age=(t-start)%period;
    if(age>=length || start+index*period+length>gap.until-100)return;
    // Give each ladder at most one helmet fiddler. Alternate the gesture
    // with an occasional glance rather than endlessly looping the same pose.
    int kind=(who+int(variation(188)%3))%3;
    if(kind==1 && index%2)kind=2;
    if(!loaded && !p.climbing && kind!=1){
      // Stay inside the two-pixel spare clearance of the queue.
      int offset=age<135 || age>=835?0:age<290 || age>=680?1:2;
      p.x+=offset*p.face;
      if(age>=485 && age<880)p.face=-p.face;
      p.step=age<390 || age>=580?stride(t,who):0;
    }else if(!loaded && kind==1){
      // Lift one glove past the brim, rub twice, lower the elbow.
      p.gesture=age<155 || age>=815?Gesture::Elbow:
        (age>=260 && age<420)||(age>=545 && age<705)?Gesture::Scratch:Gesture::Brim;
    }else{
      if(age>=165 && age<775)p.face=-p.face;
      if(age>=440 && age<545)p.gesture=Gesture::Blink;
      if(kind==2 && age>=330 && age<580)p.step=p.face;
    }
  }
  Pose porter(const Move& m,int t) const {
    const int role=porterId(m);
    if(concert && (t<begin || t>=turn)){
      const bool out=t>=turn;
      auto site=queuePose(m,out?turn-1:begin);
      return journey(role,t,site.x,floorY,2+m.porter,out!=m.supply());
    }
    return queuePose(m,t);
  }
  Pose queuePose(const Move& m,int t) const {
    int d=m.digit,advance=0;
    const auto& lead=crew[m.giver];
    if(helpers[d]==2) {
      auto& a=moves[front[d]];auto& b=moves[back[d]];
      float u=m.supply()?progress(t,a.stop,b.start):1.f-progress(t,b.stop,a.start);
      advance=mix(0,queueGap,u);
    }
    // A ground runner waits one position back until both climbers have
    // returned. This keeps the foot of the ladder clear during a crossing.
    if(bridges && (moves[0].digit==d || moves[0].other==d)){
      const Move& cross=moves[0];
      float wait=m.supply()?progress(t,cross.start-450,cross.start)
                            :1-progress(t,cross.stop,cross.stop+450);
      advance-=mix(0,queueGap,wait);
    }
    int rank=line[d/2]+m.porter,who=8+2*d+m.porter;
    bool out=t>=turn;
    int pos=travel(t,d,rank)-queueLength(d,out);
    int x=lead.x()+(advance-m.porter*queueGap+(pos<0?pos:0))*lead.side(out);
    bool walking=pos<0 || (advance%queueGap!=0);
    int direction=out && (!lively || walking)?-lead.side(true):lead.side();
    if(advance>0 && advance<queueGap)direction=(m.supply()?1:-1)*lead.side();
    Pose p{x,floorY,direction,walking?stride(t,who):0,false};
    if(lively && !walking) {
      Rest gap{pace(d,rank,false).at(queueLength(d),span),
               end-pace(d,rank,true).at(queueLength(d,true),exitSpan)};
      gap.busy(t,m.start,m.stop);
      if(helpers[d]==2){
        const auto& a=moves[front[d]];const auto& b=moves[back[d]];
        gap.busy(t,m.supply()?a.stop:b.stop,m.supply()?b.start:a.start);
      }
      if(bridges && (moves[0].digit==d || moves[0].other==d)){
        const auto& cross=moves[0];
        if(m.supply())gap.busy(t,cross.start-450,cross.start);
        else gap.busy(t,cross.stop,cross.stop+450);
      }
      idle(p,who,t,gap,m.supply()?t<m.start:t>=m.stop);
    }
    return p;
  }
  Pose pose(const Climber& j,int t) const {
    int role=workers[j.digit][j.level];
    if(concert && (t<begin || t>=turn))
      return journey(role,t,j.x(),j.feet(),j.level,stock(role,t)>0);
    int who=2*j.digit+j.level;
    int pos=position(j,t);
    int x=j.x()+(pos<0?pos*j.side(t>=turn):0);
    int y=pos<0?floorY:floorY-pos;
    if(y<j.feet())y=j.feet();
    int step=y==j.feet()?0:stride(t,who);
    if(t>=begin && t<turn)for(int i=0;i<total;++i){
      const auto& m=moves[i];
      if(t<m.start || t>=m.stop || (m.digit!=j.digit && m.other!=j.digit))continue;
      float u=m.fraction(t);
      if(m.across() && j.level){
        int side=j.digit<2?1:-1,meet=side==1?23:40;
        // The empty-handed receiver goes first and waits at the curb.
        // On the return, the giver watches the loaded worker set off.
        if(lively && j.digit==m.other && u<.4f)u=fminf(.4f,u+.065f);
        if(lively && j.digit==m.digit && u>.6f)u=fmaxf(.6f,u-.065f);
        y=mix(j.feet(),floorY,Move::descent(u));
        x=mix(j.x(),meet,Move::street(u));
        bool paused=u>=.4f && u<=.6f;
        step=(u<.09f || u>.91f || paused)?0:stride(t,who,120);
        return {x,y,(u<=.6f?1:-1)*side,step,y!=floorY};
      }
      if(m.porter>=0 && !crew[m.giver].level) {
        u=(m.delivery(t)-.36f)/.64f;
      }else if(!m.pass())continue;
      float f=Move::approach(u);
      int offset=mix(0,3,f),direction=j.level?-1:1;
      y+=direction*offset;
      if(f>0 && f<1)step=(offset%2?1:-1)*direction;
      break;
    }
    Pose p{x,y,t<turn || (lively && y==j.feet())?j.side():-j.side(true),step,y!=floorY};
    if(lively && y==j.feet() && !step){
      int index=workers[j.digit][j.level];
      Rest gap=wait(j);
      for(int i=0;i<total;++i){
        const auto& m=moves[i];
        if(m.giver==index || m.taker==index || (m.porter>=0 && m.digit==j.digit && j.level))
          gap.busy(t,m.start,m.stop);
      }
      idle(p,who,t,gap,stock(index,t)!=0);
    }
    return p;
  }
  int stock(int index,int t) const {
    int n=0;
    for(int i=0;i<total;++i){
      const auto& m=moves[i];
      if(m.porter>=0)continue;
      if(m.giver==index && m.src<0 && t<m.start)++n;
      if(m.taker==index && m.dst<0 && t>=m.stop)++n;
    }
    return n;
  }
};
struct Canvas {
  Ink pixels[64*64]{};
  void dot(int x,int y,Ink c){if(unsigned(x)<64 && unsigned(y)<64) pixels[64*y+x]=c;}
  void box(int x,int y,int w,int h,Ink c) {
    for(int j=0;j<h;++j) for(int i=0;i<w;++i) dot(x+i,y+j,c);
  }
  // Calendar stays in rows 3..9, above the tallest moving segment.
  void calendar(const Clock& date,float phase=-1.f) {
    enum Letter { S=10,U,T,W,H,F,R,A,D,E,M,O,N,I };
    static constexpr uint8_t font[][7]={
      {14,17,17,17,17,17,14}, {4,12,4,4,4,4,14}, {14,17,1,2,4,8,31},
      {30,1,1,14,1,1,30}, {2,6,10,18,31,2,2}, {31,16,16,30,1,1,30},
      {14,16,16,30,17,17,14}, {31,1,2,4,8,8,8}, {14,17,17,14,17,17,14},
      {14,17,17,15,1,1,14},
      {15,16,16,14,1,1,30}, // S
      {17,17,17,17,17,17,14}, // U
      {31,4,4,4,4,4,4}, // T
      {17,17,17,21,21,21,10}, // W
      {17,17,17,31,17,17,17}, // H
      {31,16,16,30,16,16,16}, // F
      {30,17,17,30,20,18,17}, // R
      {14,17,17,31,17,17,17}, // A
      {30,17,17,17,17,17,30}, {31,16,16,30,16,16,31},
      {17,27,21,21,17,17,17}, {14,17,17,17,17,17,14},
      {17,25,25,21,19,19,17}, // N
      {14,4,4,4,4,4,14} // I
    };
    auto printGlyph=[&](int x,int index,Ink ink) {
      for(int y=0;y<7;++y) for(int col=0;col<5;++col)
        if(font[index][y]&(16>>col)) dot(x+col,3+y,ink);
    };
    // Never invent a date when neither the RTC nor the network has time.
    if(date.day<1 || date.day>31 || date.month<1 || date.month>12 || unsigned(date.dow)>6) {
      for(int k=0;k<4;++k) printGlyph(20+6*k,D+k,0xffad43);
      return;
    }
    static constexpr int days[7][3]={{S,U,N},{M,O,N},{T,U,E},{W,E,D},{T,H,U},{F,R,I},{S,A,T}};
    constexpr Ink weekday=0x64b3cb,numeral=0xa9dbea;
    if(phase>=0)for(int y=0;y<7;++y)for(int x=0;x<7;++x){
      Ink c=moonPixel(phase,x,y);
      if(c)dot(3+x,3+y,c);
    }
    for(int k=0;k<3;++k)printGlyph(13+6*k,days[date.dow][k],weekday);
    printGlyph(34,date.day/10,numeral);
    printGlyph(40,date.day%10,numeral);
    box(46,8,2,2,weekday);
    printGlyph(49,date.month/10,numeral);
    printGlyph(55,date.month%10,numeral);
  }
  void backdrop(const View& v) {
    // At 0.1% these facades still occupy different HUB75 channel slots
    // (blue, teal and violet). Neighbours must never share a silhouette.
    const auto& heights=skylineHeights;
    static constexpr Ink palette[]={0x10234f,0x0b5365,0x4b2b70};
    static constexpr uint8_t buildings[]={0,1,2,0,1,0,2,1,0,1,2,0,2,1,0,2};
    for(int b=0;b<16;++b) {
      int top=floorY-heights[b]+1;
      const Ink facade=palette[buildings[b]];
      box(b*4,top,4,heights[b],facade);
      if(heights[b]>=9) box(4*b+1,top-2,1,2,0x476885);
      // Independent, slow fades. A room remains lit for tens of seconds.
      for(int j=top+1;j<floorY;j+=3) {
        uint32_t room=uint32_t(b*4+(j-top)/3+1);
        uint32_t seed=room*2654435761u;
        uint32_t cycle=61000+(seed>>16)%37000;
        uint32_t age=(v.townMs%cycle+seed%cycle)%cycle;
        uint32_t on=cycle/4+(seed>>10)%8000;
        float a=ease(progress(age,0,850))*(1-ease(progress(age,on,on+950)));
        // An unlit room belongs to its own building, even mid-fade.
        const Ink window=blend(shade(facade,185),seed&32?0xcd9436:0xb26a36,a);
        dot(b*4+1+(j+b)%2,j,window);
      }
    }
    box(0,56,64,1,0x5589a1);
    box(0,57,64,1,0x1b3750);
    for(int x=0;x<64;x+=8) {
      box(x,57,2,1,0x304c64);
      dot(x+6,56,0xb7e6fb);
    }
    if(v.showSeconds) {
      for(int x=0;x<60;++x) {
        Ink c=x<v.live.second ? 0x38bacc:0x1b334d;
        if(x==v.live.second) c=0xffde7a;
        dot(x+2,61,c);
        if(x%5==0) dot(x+2,60,shade(c,170));
      }
    }
    calendar(v.live,v.moon);
  }
  // Keep the selected RGB value on the ridge. At full channel strength
  // the two bevels use 21 and 8 of 65 light slots on this panel.
  static Ink bevel(Ink c,int light) {return shade(c,130+light);}
  void segment(int x,int y,bool vert,Ink c) {
    for(int dh=-1;dh<=1;++dh) {
      int r=dh==0?5:4;
      Ink col=dh==0?c:bevel(c,dh<0?30:-30);
      if(vert) box(x+dh,y-r,1,2*r+1,col);
      else box(x-r,y+dh,2*r+1,1,col);
    }
  }
  void load(int x,int y,float angle,Ink c) {
    // Inverse mapping preserves the 11×3 bevel at every angle.
    float a=cosf(angle),b=sinf(angle);
    if(fabsf(b)<.04f){segment(x,y,false,c);return;}
    if(fabsf(a)<.04f){segment(x,y,true,c);return;}
    // Project the upper-left light onto the rotating bar normal. This
    // keeps the lit edge on the left when the bar reaches vertical.
    const int light=int(lroundf(30*fminf(1.f,fmaxf(-1.f,a-b))));
    const Ink upper=bevel(c,light),lower=bevel(c,-light);
    for(int j=-5;j<=5;++j)for(int i=-5;i<=5;++i){
      float u=i*a+j*b,v=j*a-i*b;
      if(fabsf(v)>1.5f || fabsf(u)+fabsf(v)>5.5f)continue;
      dot(x+i,y+j,fabsf(v)<.5f?c:(v<0?upper:lower));
    }
  }
  void ladder(int x,int top) {
    for(int y=floorY-1;y>=top;--y) {
      if((floorY-y)%4==2) box(x-2,y,5,1,0x50758a);
      dot(x-3,y,0x88a5b4);dot(x+3,y,0x5b7c97);
    }
    if(top<floorY) {dot(x-3,top,0xff9f42);dot(x+3,top,0xff9f42);}
  }
  // Tiny helmet-mounted umbrellas. The hinged ribs close on the last few
  // steps to a ladder. Paint these before ladders, loads and hands so even
  // a neighbouring climber always stays in front of the fabric.
  void canopy(int x,int spread,bool cool){
    if(spread<1)return;
    const int top=floorY-14;
    const Ink bright=cool?0x22e7dd:0xff5564;
    const Ink dark=cool?0x0981bd:0xc41c51;
    const Ink stripe=cool?0xffef99:0xfff3dd;
    if(spread>=4){
      dot(x,top,0xffcf59);
      box(x-2,top+1,5,1,stripe);
      dot(x,top+1,bright);
      box(x-4,top+2,9,1,bright);
      for(int s:{-1,1}){
        dot(x+s,top+2,stripe);
        dot(x+s*2,top+2,stripe);
        dot(x+s*4,top+2,dark);
      }
      for(int dx=-5;dx<=5;++dx){
        int a=abs(dx);
        dot(x+dx,top+3,(a==2 || a==3)?stripe:a==5?dark:bright);
        if(a==5 || a==2)dot(x+dx,top+4,a==5?dark:shade(stripe,190));
      }
    }else{
      int r=1+spread;
      box(x-r,top+3,2*r+1,1,dark);
      box(x-r+1,top+2,2*r-1,1,bright);
      for(int s:{-1,1})dot(x+s*(r-1),top+3,stripe);
      dot(x,top+1,0xffcf59);
    }
    dot(x,top+4,0xffc149);
  }
  void worker(int x,int feet,int face,int step,bool climb,bool lift,
              Gesture gesture=Gesture::Still,bool rainGear=false) {
    const int y=feet-9;
    const Ink gold=0xffad18, highlight=0xffeb7a, skin=0xffbd8a,blue=0x2189ed;
    // Transparent sprite: paint only occupied pixels over the existing scene.
    // Boots and moving blue dungarees
    for(int s:{-1,1}) {
      int boot=feet-(step*s>0?1:0);
      int foot=x+s*(step && !climb?2:1);
      box(foot,y+7,1,boot-y-7,blue);
      box(foot-(face<0),boot,2,1,0x7f9cae);
    }
    box(x-1,y+5,3,3,blue);
    box(x-2,y+5,5,1,0xff6627);box(x-1,y+6,3,1,0xffd849);
    for(int s:{-1,1}) {
      int hand=lift?y+2:climb?y+4+step*s:y+6+step*s;
      box(x+3*s,hand<y+5?hand:y+5,1,1+abs(hand-y-5),0xff6226);
      dot(x+3*s,hand,0xffecd4);
    }
    box(x-2,y+3,5,2,0x9d4827);
    box(x-1+face,y+3,3,2,skin);
    if(gesture!=Gesture::Blink)dot(x+face,y+3,0x1c151b);
    box(x-1,y,3,1,highlight);box(x-2,y+1,5,1,gold);
    dot(x-1,y+1,highlight);box(x-3,y+2,7,1,0xff8b12);
    // When folded only the striped band remains on the hard hat itself.
    if(rainGear)for(int s:{-1,1}){
      dot(x+s,y+1,0xfff3dd);
      dot(x+2*s,y+1,0xed4655);
    }
    if(gesture>=Gesture::Elbow && !lift){
      int hand=gesture==Gesture::Elbow?3:gesture==Gesture::Brim?2:1;
      int elbow=x+3*face;
      box(elbow,y+hand,1,6-hand,0xff6327);
      box(elbow,y+hand,1,2,0xfff2d3);
      if(hand==1)dot(elbow-face,y+hand,0xfff2d3);
    }
  }
  // A gloved hand extends to the end of the bar alongside the ladder.
  void reach(int x,int feet,int side,int hand) {
    const int shoulder=feet-4;
    for(int y=shoulder;y!=hand;y+=(hand>shoulder?1:-1))
      dot(x+3*side,y,0xff6824);
    dot(x+3*side,hand,0xff9139);
    dot(x+4*side,hand,0xfff2d3);
  }
  void overhead(const Pose& p) {
    for(int s:{-1,1}) {
      box(p.x+s*3,p.feet-9,1,3,0xff6824);
      dot(p.x+s*3,p.feet-10,0xfff2d3);
    }
  }
  static Ink blend(Ink a,Ink b,float u){
    Ink c=0;
    for(int shift:{16,8,0})c|=Ink(mix((a>>shift)&255,(b>>shift)&255,u))<<shift;
    return c;
  }
  void crewScene(const Plan& plan,const View& v) {
    const int t=v.phase;
    if(!plan.count || t<0 || t>=end)return;
    const auto color=[&](int digit){return digit<2?v.hour:v.minute;};
    Pose people[8]{};
    bool working[8]{},carrying[8]{};
    int arms[8]{},hands[8]{},extend[8]{};
    for(int i=0;i<plan.count;++i){
      const auto& j=plan.crew[i];
      people[i]=plan.pose(j,t);
      const auto& p=people[i];
      if(v.rainGear && !p.dancing && !p.climbing && (t<plan.begin || t>=turn) && !plan.stock(i,t))
        canopy(p.x,abs(j.x()-p.x),j.level!=0);
    }
    if(v.rainGear)for(int i=0;i<plan.total;++i){
      const auto& m=plan.moves[i];
      if(m.porter<0)continue;
      int freeMs=m.supply()?t-m.stop:m.start-t;
      auto p=plan.porter(m,t);
      if(freeMs>0 && !p.dancing)canopy(p.x,freeMs/65,m.porter==0);
    }
    for(int i=0;i<plan.count;++i){
      const auto& j=plan.crew[i];
      if(i && plan.crew[i-1].digit==j.digit)continue;
      int reach=plan.position(j,t)+4;
      if(reach>0)ladder(j.x(),mix(floorY,j.feet()-9,ease(progress(reach,0,13))));
    }
    for(int i=0;i<plan.count;++i){
      const auto& j=plan.crew[i];
      const auto& p=people[i];
      if(!p.emptyTrip && plan.stock(i,t)){
        carrying[i]=working[i]=true;
        segment(p.x,p.feet-11,false,color(j.digit));
      }
    }
    // Porters queue on the street. The leading porter steps through to
    // clear the foot of the ladder for the next one.
    for(int i=0;i<plan.total;++i){
      const Move& m=plan.moves[i];
      if(m.porter<0)continue;
      Pose p=plan.porter(m,t);
      if(p.dancing)continue;
      bool loaded=!p.emptyTrip && (m.supply()?t<m.start:t>=m.stop);
      bool handing=t>=m.start && t<m.stop && m.delivery(t)<.36f;
      if(loaded)segment(p.x,p.feet-11,false,color(m.digit));
      if(handing)p.face=m.side();
      worker(p.x,p.feet,p.face,p.step,false,loaded || handing,p.gesture,v.rainGear);
      if(loaded)overhead(p);
      if(handing && m.delivery(t)>.12f)reach(p.x,p.feet,p.face,48);
    }
    struct Bar {int x,y;float angle;};
    constexpr float rightAngle=1.57079633f;
    const auto between=[](Bar a,Bar b,float u){
      float f=ease(u);
      return Bar{mix(a.x,b.x,f),mix(a.y,b.y,f),a.angle+(b.angle-a.angle)*f};
    };
    const auto grip=[&](int k,int side,int y,int length=4){
      people[k].face=arms[k]=side;hands[k]=y;extend[k]=length;
    };
    for(int i=0;i<plan.total;++i){
      const Move& m=plan.moves[i];
      int x=digitX[m.digit]+6,origin=digitX[m.other];
      if(m.dst>=0 && t>=m.stop && t<m.stop+230) {
        int drift=(t-m.stop)/80;
        for(int sign:{-1,1}){
          dot(origin+offX[m.dst]+sign*(2+drift),offY[m.dst]-2-drift,0xfff49e);
          dot(origin+offX[m.dst]+sign*(4+drift),offY[m.dst]+1+drift,0xff9337);
        }
      }
      if(t<m.start || t>=m.stop)continue;
      float u=m.fraction(t);
      const auto target=[&](int d,int slot,int index){
        if(slot<0)return Bar{people[index].x,people[index].feet-11,0};
        return Bar{digitX[d]+offX[slot],offY[slot],vertical(slot)?rightAngle:0.f};
      };
      auto& a=people[m.giver];auto& b=people[m.taker];
      Bar from=target(m.digit,m.src,m.giver),to=target(m.other,m.dst,m.taker),bar{};
      Ink c=color(m.digit);
      int railSide=0;
      float shine=0;
      if(m.across()){
        // Follow a real climber down to the road. Only the person
        // carrying the bar lifts their gloves. Both hold it at the curb.
        int side=m.digit<2?1:-1;
        Bar lift{a.x,a.feet-11,0},lower{b.x,b.feet-11,0};
        Bar shared{32,floorY-5,0};
        auto swing=[&](Bar slot,Bar held,int id,float z){
          if(!vertical(id))return between(slot,held,z);
          // Rotate outside the helmet before lifting.
          slot.angle=offX[id]>6?rightAngle:-rightAngle;
          Bar edge{slot.x,held.y+3,slot.angle};
          return z<.35f?between(slot,edge,z/.35f):between(edge,held,(z-.35f)/.65f);
        };
        if(u<.09f)bar=swing(from,lift,m.src,u/.09f);
        else if(u<.40f)bar=lift;
        else if(u<.47f)bar=between(lift,shared,(u-.40f)/.07f);
        else if(u<=.53f)bar=shared;
        else if(u<.60f)bar=between(shared,lower,(u-.53f)/.07f);
        else if(u<.91f)bar=lower;
        else bar=swing(to,lower,m.dst,(1.f-u)/.09f);
        if(u<=.40f)working[m.giver]=carrying[m.giver]=true;
        if(u>=.60f)working[m.taker]=carrying[m.taker]=true;
        if(u>.40f && u<.54f)grip(m.giver,side,mix(floorY-10,shared.y,ease(fminf(1,(u-.4f)/.07f))));
        if(u>.46f && u<.60f)grip(m.taker,-side,mix(shared.y,floorY-10,ease(fmaxf(0,(u-.53f)/.07f))));
        float fade=fminf(1.f,fmaxf(0.f,(u-.44f)/.12f));
        c=blend(c,color(m.other),ease(fade));
      }else if(m.porter>=0) {
        // A street delivery passes the lower worker first. For the upper
        // level continue up the very same rail, with a second handoff.
        const int low=plan.workers[m.digit][1],high=plan.workers[m.digit][0];
        const int side=m.side(),rail=x+side*5;
        float z=m.delivery(t);
        const bool upstairs=plan.crew[m.giver].level==0;
        Bar held{x,floorY-11,0},shared{rail,43,rightAngle};
        Bar bottom{rail,plan.crew[low].feet()-5,rightAngle},slot=m.supply()?to:from;
        if(z<.16f)bar=between(held,shared,z/.16f);
        else if(z<.23f)bar=shared;
        else if(z<.36f)bar=between(shared,bottom,(z-.23f)/.13f);
        else if(!upstairs)bar=between(bottom,slot,(z-.36f)/.64f);
        else {
          float f=(z-.36f)/.64f;
          Bar top{rail,plan.crew[high].feet()-5,rightAngle};
          float approach=Move::approach(f);
          bar={rail,mix(f<.5f?bottom.y:top.y,27,approach),rightAngle};
          if(f>.80f)bar=between(top,slot,(f-.80f)/.20f);
          people[high].face=people[low].face=side;
          if(f<.56f)grip(low,side,mix(bottom.y,29,approach));
          if(f>=.44f)grip(high,side,mix(top.y,25,approach));
        }
        if(z>=.14f && (z<.36f || !upstairs))grip(low,side,z<.23f?39:bottom.y);
        if(z>=.16f && z<=(upstairs?.87f:.36f)){
          railSide=side;shine=1.f-(z-.16f)/(upstairs?.71f:.20f);
        }
      }else if(!m.pass()) {
        Bar held{x,a.feet-11,0};
        if(m.spare())bar=between(from,to,u);
        else bar=u<.5f?between(from,held,u*2):between(held,to,2*u-1);
        working[m.giver]=true;
        if(bar.y==held.y && bar.x==x)carrying[m.giver]=true;
        a.face=bar.x<x?-1:1;
      } else {
        const int side=m.side(),rail=x+side*5;
        float approach=Move::approach(u);
        int middle=plan.crew[m.giver].high?27:31;
        Bar start{rail,plan.crew[m.giver].feet()-5,rightAngle};
        Bar finish{rail,plan.crew[m.taker].feet()-5,rightAngle};
        if(u<.20f)bar=between(from,start,u/.20f);
        else if(u>.80f)bar=between(finish,to,(u-.80f)/.20f);
        else {
          bar={rail,mix(u<.5f?start.y:finish.y,middle,approach),rightAngle};
          railSide=side;shine=(u-.20f)/.60f;
          if(m.giver>m.taker)shine=1.f-shine;
        }
        a.face=b.face=side;
        for(int k:{int(m.giver),int(m.taker)}) {
          bool giver=k==m.giver;
          if((giver && u<.56f) || (!giver && u>=.44f))
            grip(k,side,mix(plan.crew[k].feet()-5,middle+(plan.crew[k].level?2:-2),approach));
        }
      }
      load(bar.x,bar.y,bar.angle,c);
      if(railSide) {
        for(int y=bar.y-4;y<=bar.y+4;++y)dot(bar.x+railSide,y,shade(c,90));
        dot(bar.x,bar.y-5,0xfffcde);dot(bar.x,bar.y+5,0xfffcde);
        dot(bar.x,bar.y+mix(-4,4,shine),0xffffff);
      }
    }
    for(int i=0;i<plan.count;++i){
      const auto& p=people[i];
      if(p.dancing)continue;
      worker(p.x,p.feet,p.face,p.step,p.climbing,working[i],p.gesture,v.rainGear);
      if(carrying[i])overhead(p);
      if(arms[i]){
        reach(p.x,p.feet,arms[i],hands[i]);
        for(int k=4;k<=extend[i];++k)dot(p.x+k*arms[i],hands[i],k==extend[i]?0xfff2d3:0xff9139);
      }
    }
  }
  void base(const View& v,const Plan& plan) {
    for(auto &p:pixels)p=0;
    backdrop(v);
    for(int d=0;d<4;++d) {
      Ink color=d<2?v.hour:v.minute;
      if(!color)continue;
      unsigned mask=plan.mask(d,v.phase);
      for(int i=0;i<7;++i)
        if(mask&(1<<i))segment(digitX[d]+offX[i],offY[i],vertical(i),color);
    }
    if(v.hour && v.minute) for(int y:{21,33})
      box(31,y-1,2,3,v.live.second%2?0x31607c:0x87e1fa);
  }
  void draw(const View& v) {
    Plan plan(v);
    base(v,plan);
    crewScene(plan,v);
  }
};
} // namespace crew

namespace crew {
constexpr int demoLength=15800+early;
inline void demo(View& v,int ms,const Clock* date=nullptr) {
  v.demo=true;v.townMs=ms;
  v.before={20,59,59,0,0,0}; v.after={21,0,0,0,0,0};
  v.phase=ms-1600;
  v.live=v.phase<turn?v.before:v.after;
  if(date) {
    v.live.day=date->day;v.live.month=date->month;v.live.dow=date->dow;
  }
  v.live.second=(arrive+v.phase)/1000%60;
  if(v.phase>=end || v.phase<0) {
    v.before=v.after=v.live;
    v.phase=-1;
  }
}
template<class LocalClock>
inline void realTime(View& v,int64_t sec,int ms,bool animate,LocalClock local) {
  v.demo=false;v.townMs=animate?uint32_t(sec*1000+ms):0;
  v.live=v.before=v.after=local(sec);
  int pos=v.live.second*1000+ms;
  v.phase=-1;
  if(!animate) return;
  if(pos>=arrive) {
    v.phase=pos-arrive;
    v.after=local(sec+(60-v.live.second));
  } else if(pos<end-turn) {
    v.phase=pos+turn;
    v.before=local(sec-v.live.second-1);
  }
}
constexpr int secondsOfDay(int h,int m,int s){return (h*60+m)*60+s;}
constexpr bool nightAt(int sec,int start,int stop) {
  // A zero length interval disables automatic dimming.
  return start<=stop ? sec>=start && sec<stop : sec>=start || sec<stop;
}

// At 16 MHz, 64x64 1:32 and 120 Hz minimum refresh the eight HUB75
// planes get 1,1,1,2,4,8,16,32 slots. Below the driver's minimum OE pulse
// dim in light output space. No temporal dithering or skipped frames.
struct DimmingCurve {
  uint8_t weight[256]{};
  uint8_t value[9][256]{};
  static constexpr int slots(int q){return (q>>2)+(q&1)+((q>>1)&1);}
  constexpr DimmingCurve(){
    for(int c=0;c<=255;++c) {
      double light=c*(100.0/255),ratio=(light+16)/116;
      int q=int(255*(light<=8?light/902.3:ratio*ratio*ratio)+0.5);
      while(c && q<255 && slots(q)<weight[c-1])++q;
      weight[c]=slots(q);
    }
    for(int scale=1;scale<10;++scale) {
      int out=0;
      for(int c=0;c<=255;++c){
        int target=(weight[c]*scale+5)/10;
        while(out<c && weight[out]<target)++out;
        value[scale-1][c]=out;
      }
    }
  }
};
inline constexpr DimmingCurve curve{};
struct Level {
  int driver;
  const uint8_t* lut;
  Ink apply(Ink c) const {
    if(!lut || !c)return c;
    return (Ink(lut[(c>>16)&255])<<16) | (Ink(lut[(c>>8)&255])<<8) | lut[c&255];
  }
};
inline Level brightness(float percent){
  if(!(percent>=0.1f))percent=0.1f;
  if(percent>100)percent=100;
  int tenths=int(percent*10+0.5f);
  if(tenths<10)return {3,curve.value[tenths-1]};
  return {(tenths*255+500)/1000,nullptr};
}
} // namespace crew
