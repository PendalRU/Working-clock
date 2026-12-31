#pragma once
#include <stdint.h>
#include <math.h>
#include <stdio.h>
#include <initializer_list>
#include <stdlib.h>
#include <algorithm>
#include "Segments.hpp"
#include "Moon.hpp"
#include "Horizon.hpp"
#include "Streets.hpp"

// All coordinates, artwork and scheduling are native to this 64 x 64 panel.
// The seven-segment masks, face formatting and diff come from SegmentCrew.
namespace crew {
using Ink = uint32_t;
inline float rgb[2][3] = {{.72f,.94f,1.f},{1.f,.72f,.22f}};
constexpr Ink frost=0xb8efff, honey=0xffb838;
constexpr int floorY=street::ground, cityTop=37;
// Five extra rungs at 40 ms per pixel. Leave the minute boundary fixed.
constexpr int early=3500, arrive=52000-early, turn=60000-arrive, end=turn+4550;
constexpr int digitX[4]={1,16,35,50};
inline constexpr uint8_t skylineHeights[16]={7,12,8,5,10,7,14,9,6,11,8,5,8,13,7,10};
constexpr int offX[7]={6,11,11,6,1,1,6};
constexpr int offY[7]={11,17,29,35,29,17,23};
constexpr int digitTop=offY[0]-1;
static_assert(Horizon::topRow==offY[scene::G]);
static_assert(digitTop==10 && offY[3]+2==cityTop && floorY-cityTop+1==25 && floorY+2==63);
constexpr int windowX(int b,int y) {
  const int roof=floorY+1-skylineHeights[b];
  return b*4+1+((y-roof+1+b)&1);
}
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
  // Uptime can drift relative to the wall clock. Fade only at a real minute
  // boundary. A still frame uses the settled part of the second.
  int secondMs=700;
  float moon=-1.f;
  bool demo=false, showSeconds=true;
  Ink hour=frost, minute=honey;
  bool lively=true, rainGear=false, performers=false;
  Horizon horizon{};
  bool trees=false, snowy=false;
  int treeMonth=0;
  float outsideTemp=NAN;
  int gust=0;  // Screen direction to lean into the wind, -1 or +1.
  bool lanterns=false;
  bool drops=false;
  int edgeMs=0; // Extra approach/departure time only for a spilled bar.

  // Keep the solar lighting when the user hides the sky. Between the two
  // minute samples the light advances continuously, even with motion off.
  void setSky(Horizon sky,float nextSun,float fraction,const Clock& local,bool visible) {
    if(sky.valid) {
      sky.sun.altitude+=(nextSun-sky.sun.altitude)*fraction;
    } else {
      // Local-time fallback until the home zone is available.
      int sec=3600*local.hour+60*local.minute+local.second;
      sky.sun.altitude=-8+22*(progress(sec,6*3600,9*3600)-progress(sec,17*3600,20*3600));
    }
    horizon=sky;
    if(!visible)horizon.valid=false;
  }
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
  int16_t footAt[2]{};
  int x() const {return digitX[digit]+6;}
  // On the higher rung a carried top bar sits exactly on row 11. Raising
  // that worker any further would take its rotating load into the header.
  int feet() const {return (level?41:24)-(high?2:0);}
  int side(bool out=false) const {return (out?leftOut:leftIn)?1:-1;}
  int gate(bool out=false) const {return side(out)>0?-8:71;}
  int order(bool out=false) const {return out?exitRank:rank;}
  int walk(bool out=false) const {
    return abs(x()-gate(out))+order(out)*spacing;
  }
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
  bool topTurn() const {return !across() && src==scene::A && dst==scene::F;}
  bool slide() const {return !across() && src==scene::F && dst==scene::B;}
  bool middleTurn() const {return !across() && src==scene::G && dst==scene::B;}
  bool toTop() const {return !across() && src==scene::B && dst==scene::A;}
  bool lowerSlide() const {return !across() && ((src==scene::E && dst==scene::C) ||
                                               (src==scene::C && dst==scene::E));}
  bool toBottom() const {return !across() && src==scene::C && dst==scene::D;}
  bool eastRailBlocked=false;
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
    if(eastRailBlocked)return -1;
    int slot=(vertical(src) || dst<0)?src:dst;
    return offX[slot]<6?-1:1;
  }
};
enum class Persona : uint8_t { Builder, Coffee, Sleepy, Chief };
enum class Gesture : uint8_t {
  Still, Blink, Elbow, Brim, Scratch, Cup, Sip, Yawn, Nap, Wave, Salute
};
struct HardHat {
  Ink crown, shell, brim;
};
inline constexpr HardHat hats[]={
  {0xffeb7a,0xffad18,0xff8b12}, // Builder
  {0x90ffe4,0x24f5bc,0x00c3ad}, // Coffee
  {0xf2ceff,0xd78dff,0xac57fc}, // Sleepy
  {0xffc7ba,0xff5d57,0xff2344}  // Chief
};
struct Pose {
  int x,feet,face,step;
  bool climbing;
  Gesture gesture=Gesture::Still;
  bool dancing=false;   // Draw this person only in the dance layer.
  bool emptyTrip=false; // Legs between the dance floor and the supply gate.
  bool walking=false;   // A road leg, independent of the legacy step timer.
  int spill=-1;         // Milliseconds since losing the overhead grip.
};

// One cycle is two steps. The support heel retreats exactly one local
// pixel per pixel of forward travel, even when the renderer skips a frame.
struct Footfall {
  struct Foot {int8_t heel,lift,knee,swing;};
  static constexpr Foot natural[]={
    {2,0,1,-2},{1,0,1,-1},{0,0,0,0},{-1,0,0,1},
    {-2,0,-1,2},{-2,1,0,1},{-1,1,1,0},{1,1,1,-1}
  };
  static constexpr Foot quick[]={
    {1,0,1,-2},{0,0,0,-1},{-1,0,0,1},
    {-2,0,-1,2},{-1,1,0,1},{0,1,1,-1}
  };
  static bool shortSteps(Persona person){return unsigned(person)&1;}
  bool brisk;
  int phase;
  Footfall(int x,int face,Persona person):brisk(shortSteps(person)){
    const int cycle=brisk?6:8;
    phase=(face*x+3*int(person))%cycle;
    if(phase<0)phase+=cycle;
  }
  Foot foot(bool front) const {
    return brisk?quick[front?phase:(phase+3)%6]:natural[front?phase:(phase+4)%8];
  }
};

// Only the journeys to and from work use this gear. A loaded worker clips
// the torch to the side of the hard hat, keeping both hands on the bar.
struct WalkGear {
  int lean=0,light=0,crouch=0;
  int shoulder() const {return (lean>0)-(lean<0);}
  // A strong gust sets the whole head angle, including on a brisk walk.
  int headShift(int face,Persona person,bool walking) const {
    return lean ? lean : walking && Footfall::shortSteps(person) ? face : 0;
  }
  int lensX(int x,int face,bool loaded) const {
    return loaded?x+4*face:x+shoulder()+5*face;
  }
  static int lensY(bool loaded){return floorY-(loaded?7:4);}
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
  // The return path is planned in reverse. The same local pause therefore
  // sends an incoming worker out earlier and an outgoing worker home later.
  static constexpr int recoveryMs=1600;
  struct Spill {
    int role=-1, at=0;
    uint16_t ahead=0;
  } slip[2];
  int edgeMs=0;
  Climber crew[8]{};
  Move moves[28]{};
  int count=0,total=0,span=0,begin=early+pickup,bridges=0;
  int8_t workers[4][2]{},helpers[4]{};
  int8_t front[4]{},back[4]{};
  struct Queue {
    int16_t footAt[2]{};
    int8_t side[2][2]{};
    int8_t step=1;
  } queue[4]{};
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
      // The outside dancer handles the left depot. The lower climber
      // returns the bottom bar at 39 -> 40 and brings it in at 49 -> 50.
      outerPickup=!stock(workers[2][1],0) && !stock(workers[2][1],turn);
      assign(workers[2][0],outerPickup?0:1);
      assign(workers[2][1],outerPickup?1:0);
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
    // Let the lower dancer pass the ladder to reach the right depot
    // both when returning a bar (3 -> 4) and collecting it (4 -> 5).
    if(!line[0] && line[1]==2 && !helpers[3] && digit==3 &&
       tierNo==0 && !loaded && stock(workers[3][1],t))advance=1650;
    if(line[0] && digit==3){
      advance=tierNo==0 && !bridges && !out?2410:(out || bridges?1400:1110);
    }
    if(line[0] && digit==1 && line[0]==1 && !loaded && !outerPickup)advance=1680;
    // At midnight two porters approach from the left with full-size bars.
    // Give the one headed for the second ladder enough of a head start.
    if(line[0] && digit==1 && tierNo==1 && i<0)advance=loaded?-30:-195;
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
      return Pose{pos,floorY,face,a==b?0:stride(t,role),false,Gesture::Still,false,empty,
                  lively && a!=b && elapsed>=x && elapsed<y};
    };
    if(outerPickup && !line[0] && digit==2 && tierNo==1 && elapsed<floorAt){
      int slide=length-3530;
      if(elapsed<slide)return {start,floorY,1,0,false,Gesture::Still,true,true};
      if(elapsed<length-1820)return walk(start,49,slide,length-2310,false);
      return walk(49,dest,length-1820,floorAt,false);
    }
    if(outerPickup && line[0] && i==1 && !loaded && elapsed<floorAt){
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
      // Resolve the street exchange first, then match within each tier.
      // The entry side only breaks ties between jobs with the same number
      // of handoffs. Never disturb a segment that is staying in its socket.
      if(!(take[d]|give[d]))continue;
      const bool upperLeft=((take[d]|give[d])&upperMask) && crew[workers[d][0]].leftIn;
      const bool lowerLeft=((take[d]|give[d])&lowerMask) && crew[workers[d][1]].leftIn;
      const bool variants=lively && !concert;
      const int first=total;
      while(take[d] && give[d]) {
        int src=-1,dst=-1,best=10000;
        for(int a=0;a<7;++a)if(take[d]&(1<<a))
          for(int b=0;b<7;++b)if(give[d]&(1<<b)){
            int score=abs(offY[a]-offY[b])+abs(offX[a]-offX[b])+(tier(a)!=tier(b)?50:0);
            if(variants){
              // Coming from the left, carry the existing bottom post to
              // the left socket. From the right, fold it down instead.
              if(a==scene::C && b==(lowerLeft?scene::E:scene::D))score-=4;
              if(b==scene::B && a==(upperLeft?scene::F:scene::G))score-=4;
            }
            if(score<best){best=score;src=a;dst=b;}
          }
        add(d,d,src,dst);
        take[d]&=~(1<<src);give[d]&=~(1<<dst);
      }
      // Where a tier needs two loads, choose which one rides the ladder
      // with the climber. Both orders cost one trip per piece.
      const int surplus=take[d]|give[d];
      int preferred=0;
      if(variants){
        const int west=1<<scene::F|1<<scene::E;
        const int upper=surplus&upperMask,lower=surplus&lowerMask;
        const int nearHigh=upper&(upperLeft?west:~west);
        const int nearLow=lower&(lowerLeft?west:~west);
        preferred=(nearHigh&-nearHigh)|(nearLow&-nearLow);
      }
      int primary=0;
      for(int batch:{preferred,surplus&~preferred})for(int k=0;k<7;++k)if(batch&(1<<k)) {
        add(d,d,take[d]&(1<<k)?k:-1,give[d]&(1<<k)?k:-1);
        int bit=1<<tier(k);
        if(primary&bit)moves[total-1].porter=helpers[d]++;
        primary|=bit;
      }
      // The right posts are fixed for 0 -> 1 and 7 -> 8. Keep the spare
      // on the open side of the ladder, including horizontal deliveries.
      const int east=(1<<scene::B)|(1<<scene::C);
      for(int i=first;i<total;i++)if(moves[i].porter>=0)
        moves[i].eastRailBlocked=(from.digits[d]&to.digits[d]&east)!=0;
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
  // A step on the street and a rung on the ladder both take 40 ms.
  // Read the trip home backwards from end, with the upper worker last off.
  static constexpr int stepMs=40;
  int firstGate=early;
  static int pixelsFromFoot(int now,int at) {
    // Floor division also before reaching the foot. Keep moving off screen
    // so people from the same gate never stack up on its first pixel.
    int delta=now-at;
    return delta>=0?delta/stepMs:-1-((-1-delta)/stepMs);
  }
  void planSpill(bool out) {
    // One of twenty equally likely tickets per direction. Each actual
    // carrier owns one distinct ticket, including both porters. The two
    // draws are independent, stable across frames and midnight.
    int role=int(variation(909+out)%20);
    if(role<8 && (role>=count || !stock(role,out?turn:0)))return;
    if(role>=8){
      int d=(role-8)/2;
      if(d>=4 || (role&1)>=helpers[d] || moves[front[d]].supply()==out)return;
    }
    struct Path { int side,inside,edge; };
    auto path=[&](int i){
      int x,side,at;
      if(i<8){
        const auto& j=crew[i];
        x=j.x();side=j.side(out);at=j.footAt[out];
      }else{
        int d=(i-8)/2,k=i&1;
        const auto& q=queue[d];
        x=home(d)+(queueAdvance(d,out?end:0)-k*queueGap)*q.step;
        side=q.side[out][k];at=q.footAt[out];
      }
      int inside=side>0?x:63-x;
      return Path{side,inside,at-inside*stepMs};
    };
    auto route=path(role);
    // A porter already offscreen after a queue handoff has no visible trip.
    if(route.inside<6)return;
    auto& incident=slip[out];
    incident.role=role;
    int spot=route.inside<=7?6:8+(route.inside-8)/3;
    incident.at=route.edge+spot*stepMs;
    // At a shared gate, clear whoever crosses the edge first. At opposite
    // gates, use arrival at the ladder to preserve the order of the climb.
    auto clear=[&](int i){
      auto lane=path(i);
      if(lane.side==route.side ? lane.edge<route.edge :
         lane.edge+lane.inside*stepMs < route.edge+route.inside*stepMs)
        incident.ahead|=uint16_t(1u<<i);
    };
    for(int i=0;i<count;++i)clear(i);
    for(int d=0;d<4;++d)for(int k=0;k<helpers[d];++k)clear(8+2*d+k);
  }
  int roadTime(int role,int t)const {
    bool out=t>=turn;
    int time=out?end-t-edgeMs:t+edgeMs;
    const auto& s=slip[out];
    if(s.role==role && time<s.at)return std::min(time+recoveryMs,s.at);
    if(s.ahead&(1u<<role))return time+recoveryMs;
    return time;
  }
  void stumble(Pose& p,int role,int t)const {
    const auto& s=slip[t>=turn];
    if(s.role!=role)return;
    int age=t+edgeMs-(t>=turn?end-s.at:s.at-recoveryMs);
    if(age>=0 && age<recoveryMs){p.step=0;p.spill=age;p.walking=false;}
  }
  int firstTask(int i) const {
    int first=turn;
    for(int k=0;k<total;k++){
      const auto& m=moves[k];
      const auto& j=crew[i];
      if(m.giver==i || m.taker==i || (m.porter>=0 && j.digit==m.digit && j.level))
        if(m.start<first)first=m.start;
    }
    return first;
  }
  // With the same speed on overlapping paths, only the instant one person
  // turns onto the ladder needs checking. Leave room for a helmet and load.
  static int clearBy(int x,int side,int nextX,int nextSide,int nextTime,int space){
    int along=(nextX-x)*nextSide;
    if(side!=nextSide && along<=-11)return turn;
    return nextTime-(along+space)*stepMs;
  }
  // When just one half changes, use both gates for its two ladders.
  bool nearLeft(int x) const {
    if(count>2 && !line[0])return x<49;
    if(count>2 && !line[1])return x<15;
    return x<32;
  }
  // Don't cross the path of a worker who will be on the ground during
  // an exchange under the colon. The outside ladder can still start later.
  int beforeRelay(int x,int side,int at,bool out) const {
    if(!bridges || out)return at;
    const auto& m=moves[0];
    int lo=home(m.digit),hi=home(m.other);
    if(lo>hi){int tmp=hi;hi=lo;lo=tmp;}
    if((side>0?x>=lo-11:x<=hi+11) && at>m.start-spacing*stepMs)
      return m.start-spacing*stepMs;
    return at;
  }
  // Compute the latest safe time at each rail, then walk backwards at the
  // normal speed. Try alternative orders before changing anybody's gate.
  bool streetRoutes(bool out,bool local=false) {
    const unsigned key=out?360:320;
    const int window=out?end-turn:turn;
    int target[8]{},start[8]{},clearance[8]{};
    int bestCost=100000000,bestGate=0;
    for(int i=0;i<count;i++){
      const auto& j=crew[i];
      // Empty hands need six columns plus ten rungs of clearance.
      // An overhead bar needs eight columns plus fourteen rungs.
      clearance[i]=stock(i,out?turn:0)?spacing:16;
      if(i && crew[i-1].digit==j.digit && clearance[i]<19)clearance[i]=19;
      int ready=out?window-210:firstTask(i)-115;
      ready-=int(variation(key+60+i)%148);
      target[i]=beforeRelay(j.x(),j.side(out),ready-(floorY-j.feet())*stepMs,out);
    }
    for(int d=0;d<4;d++)if(helpers[d]){
      auto& q=queue[d];
      bool supply=moves[front[d]].supply();
      q.step=bridges?(d<2?1:-1):d==3?(supply?1:-1):(variation(301+d)&1?1:-1);
      const int advance=queueAdvance(d,out?end:0);
      auto& sides=q.side[out];
      int when=out?window-205:moves[supply?front[d]:back[d]].start-100;
      if(!out && bridges && (moves[0].digit==d || moves[0].other==d)){
        int shift=supply?moves[0].start-450:moves[0].stop;
        if(when>shift-100)when=shift-100;
      }
      for(int k=0;k<helpers[d];++k) {
        sides[k]=(variation(key+8+2*d+k)&1)?1:-1;
        if(local)sides[k]=(d<2 || nearLeft(home(d)+(advance-k*queueGap)*q.step))?1:-1;
      }
      if(helpers[d]==2 && sides[0]==q.step && sides[1]==-q.step){
        sides[0]=-q.step;sides[1]=q.step;
      }
      for(int k=0;k<helpers[d];++k){
        int x=home(d)+(advance-k*queueGap)*q.step;
        when=beforeRelay(x,sides[k],when,out);
      }
      q.footAt[out]=when;
    }
    // A group carrying spare segments enters the street last, after
    // everyone whose path intersects its queue has passed the landing.
    constexpr int orders[][4]={{0,1,2,3},{3,2,1,0},{1,2,0,3},{0,3,1,2}};
    for(int order=0;order<(count>2?4:1);order++){
      int gate=window,cost=0,n=0;
      int sequence[8];
      for(int col:orders[order])
        for(int i=0;i<count;i++)if(crew[i].digit==col)sequence[n++]=i;
      for(int d=0;d<4;++d)if(helpers[d]){
        const auto& q=queue[d];
        int advance=queueAdvance(d,out?end:0);
        for(int k=0;k<helpers[d];++k){
          int x=home(d)+(advance-k*queueGap)*q.step;
          int side=q.side[out][k];
          int departure=q.footAt[out]-abs(x-(side>0?-8:71))*stepMs;
          if(departure<gate)gate=departure;
        }
      }
      for(int r=n-1;r>=0;--r){
        int i=sequence[r];
        const auto& j=crew[i];
        int at=target[i];
        for(int z=r+1;z<n;z++){
          int k=sequence[z];
          const auto& later=crew[k];
          int limit=clearBy(j.x(),j.side(out),later.x(),later.side(out),start[k],clearance[k]);
          if(limit<at)at=limit;
        }
        for(int d=0;d<4;++d)if(helpers[d]){
          const auto& q=queue[d];
          int advance=queueAdvance(d,out?end:0);
          for(int k=0;k<helpers[d];k++){
            int x=home(d)+(advance-k*queueGap)*q.step;
            int space=(moves[front[d]].supply()!=out)?spacing:16;
            int limit=clearBy(j.x(),j.side(out),x,q.side[out][k],q.footAt[out],space);
            // A queue sliding one place may sweep the next ladder even
            // when the dormant slot is clear of the incoming path.
            int other=home(d)+(queueAdvance(d,out?0:end)-k*queueGap)*q.step;
            if(j.digit!=d && abs(other-j.x())<11 && limit>q.footAt[out]-spacing*stepMs)
              limit=q.footAt[out]-spacing*stepMs;
            if(limit<at)at=limit;
          }
        }
        start[i]=at;
        int departure=at-abs(j.x()-j.gate(out))*stepMs;
        if(departure<gate)gate=departure;
        int extra=target[i]-at;
        cost+=extra+(extra>1400?(extra-1400)*3:0);
      }
      if(gate<0)cost+=1000000-gate;
      if(cost>=bestCost)continue;
      bestCost=cost;bestGate=gate;
      for(int i=0;i<count;i++)crew[i].footAt[out]=start[i];
    }
    if(!out)firstGate=bestGate;
    return bestGate>=0 && (local || count<=2 || bestCost<7000);
  }
  void assignJobs(const int removed[4],const int added[4]){
    int take[4],give[4];
    total=bridges=0;begin=early+pickup;
    for(int d=0;d<4;d++){
      take[d]=removed[d];give[d]=added[d];helpers[d]=0;
    }
    route(take,give);schedule();
    for(int i=0;i<count;++i){
      auto& a=crew[i];
      a.high=bridges || helpers[a.digit&2] || helpers[(a.digit&2)+1];
    }
    // Keep an overhead load separate from a fixed top horizontal.
    for(int i=0;i<count;++i){
      auto& j=crew[i];
      if(!j.level && (from.digits[j.digit]&to.digits[j.digit]&(1<<scene::A)) &&
          (stock(i,0) || stock(i,turn))){
        j.high=false;
        if(i+1<count && crew[i+1].digit==j.digit)crew[i+1].high=false;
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
        crew[count++]={int8_t(d),int8_t(k),0,false,d<2,d<2};
      }
    }
    concert=v.performers;
    // Choose approaches before allocating pieces, with the same per-role
    // keys as the street planner. A frame skip cannot change the job.
    if(lively && !concert)for(int i=0;i<count;++i){
      auto& a=crew[i];
      unsigned role=2*a.digit+a.level;
      a.leftIn=variation(320+role)&1;
      a.leftOut=variation(360+role)&1;
    }
    assignJobs(take,give);
    for(int i=0;i<count;++i)++line[crew[i].digit/2];
    if(lively && !concert){
      // A crowded through route can require an earlier start than the
      // street allows. Use nearer gates instead of speeding anyone up.
      if(!streetRoutes(false)){
        for(int i=0;i<count;i++)crew[i].leftIn=nearLeft(crew[i].x());
        assignJobs(take,give);
        streetRoutes(false,true);
      }
      if(!streetRoutes(true)){
        for(int i=0;i<count;i++)crew[i].leftOut=nearLeft(crew[i].x());
        streetRoutes(true,true);
      }
      if(v.drops){
        edgeMs=v.edgeMs;
        planSpill(false);
        planSpill(true);
      }
      return;
    }
    if(v.performers){
      cast();
      // Keep the queue of spare bars visible on the inner side.
      for(int i=0;i<count;++i)if(helpers[crew[i].digit]==2)
        crew[i].leftIn=crew[i].leftOut=true;
    }
    // Workers enter in order of distance from their gate. With a different
    // exit gate, the convoy order reverses between ladders, never on one.
    for(bool out:{false,true}){
      int& length=out?exitSpan:span;
      for(int i=0;i<count;++i) {
        auto& a=crew[i];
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
  // Every pause fits inside the gap between starts, so the order remains
  // stable even while a worker turns onto a shared ladder.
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
    if(lively && !concert)return pixelsFromFoot(roadTime(workers[j.digit][j.level],t),j.footAt[t>=turn]);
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
    if(lively && !concert)return {j.footAt[0]+climb*stepMs,end-j.footAt[1]-climb*stepMs};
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
  // The same person keeps their hat through a handoff, the minute change
  // and the walk home. Leave the classic cast and the dance troupe intact.
  Persona persona(int who) const {
    if(!lively || concert)return Persona::Builder;
    // The porters are the third and fourth members of the ladder team.
    return Persona((who+(who>=8?2:0)+variation(188))&3u);
  }
  static Gesture signature(Persona person,int age){
    switch(person){
      case Persona::Coffee:
        return age<235 || age>=735?Gesture::Cup:Gesture::Sip;
      case Persona::Sleepy:
        return age<260 || age>=800?Gesture::Yawn:Gesture::Nap;
      case Persona::Chief:
        if(age<150 || age>=820)return Gesture::Elbow;
        return (age<335 || (age>=495 && age<670))?Gesture::Wave:Gesture::Salute;
      default:
        // Lift one glove past the brim, rub twice, lower the elbow.
        return age<155 || age>=815?Gesture::Elbow:
          (age>=260 && age<420)||(age>=545 && age<705)?Gesture::Scratch:Gesture::Brim;
    }
  }
  // An actor with both hands occupied can look around, but never releases
  // a load to scratch a helmet. Only idle, empty porters pace on the street.
  void idle(Pose& p,int who,int t,Rest gap,bool loaded) const {
    constexpr int standard=970;
    int available=gap.until-gap.since-200;
    if(available<standard)return;
    // Let a sleepy worker linger and the coffee drinker take a longer
    // sip. Spread the start times over long waits during hour changes.
    bool personal=!loaded && p.climbing && !concert;
    constexpr int durations[]={standard,1320,1550,1050};
    int length=personal?durations[unsigned(persona(who))]:standard;
    if(length>available)length=available;
    uint32_t beat=variation(140+who);
    int room=available-length,window=personal?3200:850;
    int start=gap.since+100+int(beat%unsigned(room<window?room+1:window+1));
    int period=2240+int((beat>>10)%800);
    if(t<start)return;
    int index=(t-start)/period,age=(t-start)%period;
    if(age>=length || start+index*period+length>gap.until-100)return;
    age=age*standard/length;
    // Alternate personal gestures with glances. Keep the porters' pacing
    // slots unchanged so adjacent members of a queue never collide.
    int kind=(who+int(variation(188)%3))%3;
    if(kind==1 && index%2)kind=2;
    if(!loaded && !p.climbing && kind!=1){
      // Stay inside the two-pixel spare clearance of the queue.
      int offset=age<135 || age>=835?0:age<290 || age>=680?1:2;
      p.x+=offset*p.face;
      if(age>=485 && age<880)p.face=-p.face;
      p.step=age<390 || age>=580?stride(t,who):0;
    }else if(!loaded && (kind==1 || (!concert && index%2==0))){
      p.gesture=signature(persona(who),age);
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
  int queueAdvance(int d,int t) const {
    int advance=0;
    const auto& m=moves[front[d]];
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
    return advance;
  }
  Pose queuePose(const Move& m,int t) const {
    const int d=m.digit,advance=queueAdvance(d,t);
    const auto& lead=crew[m.giver];
    const bool custom=lively && !concert;
    int rank=custom?count:line[d/2]+m.porter,who=8+2*d+m.porter;
    bool out=t>=turn;
    int pos=custom?pixelsFromFoot(roadTime(who,t),queue[d].footAt[out]):travel(t,d,rank)-queueLength(d,out);
    int step=custom?queue[d].step:lead.side(out);
    int side=custom?queue[d].side[out][m.porter]:lead.side(out);
    int x=lead.x()+(advance-m.porter*queueGap)*step+(pos<0?pos*side:0);
    bool walking=pos<0 || (advance%queueGap!=0);
    int direction=pos<0?(out?-side:side):step;
    if(advance%queueGap)direction=(m.supply()?1:-1)*step;
    if(!lively && out)direction=-side;
    Pose p{x,floorY,direction,walking?stride(t,who):0,false};
    p.walking=lively && walking;
    stumble(p,who,t);
    if(lively && !walking) {
      Rest gap=custom?Rest{queue[d].footAt[0],end-queue[d].footAt[1]}:
                      Rest{pace(d,rank,false).at(queueLength(d),span),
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
        Pose crossing{x,y,(u<=.6f?1:-1)*side,step,y!=floorY};
        crossing.walking=lively && y==floorY && x!=j.x() && !paused;
        return crossing;
      }
      if(m.porter>=0 && j.level && m.delivery(t)<.36f){
        // Meet the street porter three rungs lower, then follow the bar
        // back up. Reverse the same path for a piece leaving the clock.
        float z=m.delivery(t);
        float drop=fminf(z/.16f,(.36f-z)/.13f);
        int offset=mix(0,3,ease(fminf(1.f,drop)));
        y+=offset;
        if(offset>0 && offset<3)step=offset%2?1:-1;
        break;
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
    p.walking=lively && pos<0 && y==floorY;
    stumble(p,role,t);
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
  // Four-column numerals leave space for a minus and a hollow degree mark.
  // The weekday and date stay fixed across sign and digit-count changes.
  void temperature(float celsius,int left=0,int top=3,int scale=1) {
    static constexpr uint8_t compact[][7]={
      {6,9,9,9,9,9,6}, {2,6,2,2,2,2,7}, {6,9,1,2,4,8,15},
      {14,1,1,6,1,1,14}, {2,6,10,10,15,2,2}, {15,8,8,14,1,1,14},
      {6,8,8,14,9,9,6}, {15,1,1,2,4,4,4}, {6,9,9,6,9,9,6},
      {6,9,9,7,1,1,6}
    };
    const bool valid=celsius>=-90.f && celsius<=90.f;
    const int value=valid?int(lroundf(celsius)):0;
    const int n=abs(value);
    const Ink color=!valid?0x8097aa:value<0?0x7adfff:0xffcc79;
    int x=left+scale*(valid?(17-8-(n>=10?5:0)-(value<0?3:0)+1)/2:3);
    auto rect=[&](int dx,int dy,int w,int h){
      box(x+dx*scale,top+dy*scale,w*scale,h*scale,color);
    };
    auto glyph=[&](int digit){
      for(int y=0;y<7;++y)for(int col=0;col<4;++col)
        if(compact[digit][y]&(8>>col))rect(col,y,1,1);
      x+=5*scale;
    };
    if(valid){
      if(value<0){rect(0,3,2,1);x+=3*scale;}
      if(n>=10)glyph(n/10);
      glyph(n%10);
    }else{
      rect(0,3,3,1);rect(4,3,3,1);x+=8*scale;
    }
    rect(0,0,3,1);rect(0,2,3,1);
    rect(0,1,1,1);rect(2,1,1,1);
  }
  // The live header starts at the top edge. Keep DEMO in its original position.
  void calendar(const Clock& date,float celsius=NAN) {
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
    auto printGlyph=[&](int x,int index,Ink ink,int top=0) {
      for(int y=0;y<7;++y) for(int col=0;col<5;++col)
        if(font[index][y]&(16>>col)) dot(x+col,top+y,ink);
    };
    // Never invent a date when neither the RTC nor the network has time.
    if(date.day<1 || date.day>31 || date.month<1 || date.month>12 || unsigned(date.dow)>6) {
      for(int k=0;k<4;++k) printGlyph(20+6*k,D+k,0xffad43,3);
      return;
    }
    static constexpr int days[7][3]={{S,U,N},{M,O,N},{T,U,E},{W,E,D},{T,H,U},{F,R,I},{S,A,T}};
    constexpr Ink weekday=0x64b3cb,numeral=0xa9dbea;
    temperature(celsius,0,0);
    for(int k=0;k<3;++k)printGlyph(18+6*k,days[date.dow][k],weekday);
    printGlyph(37,date.day/10,numeral);
    printGlyph(43,date.day%10,numeral);
    box(49,5,2,2,weekday);
    printGlyph(52,date.month/10,numeral);
    printGlyph(58,date.month%10,numeral);
  }
  void backdrop(const View& v) {
    // Keep distinct HUB75 channel slots for neighbouring buildings even
    // at 0.1%. The old blue, teal and violet return intact after twilight.
    const auto& heights=skylineHeights;
    float sun=v.horizon.sun.altitude;
    float twilight=ease(fminf(1.f,fmaxf(0.f,(sun+8)/9)));
    float daylight=ease(fminf(1.f,fmaxf(0.f,(sun-1)/13)));
    auto light=[&](Ink night,Ink dusk,Ink day){
      return blend(blend(night,dusk,twilight),day,daylight);
    };
    const Ink palette[]={light(0x10234f,0x683075,0x9f4226),
                         light(0x0b5365,0x966044,0xc59443),
                         light(0x4b2b70,0xbb415e,0xaf575e)};
    const Ink aerial=light(0x476885,0xc3816a,0xe5b27b);
    const Ink glass[]={blend(0xb26a36,0xf2bd79,daylight),blend(0xcd9436,0xffdc99,daylight)};
    static constexpr uint8_t buildings[]={0,1,2,0,1,0,2,1,0,1,2,0,2,1,0,2};
    for(int b=0;b<16;++b) {
      int top=floorY-heights[b]+1;
      const Ink facade=palette[buildings[b]];
      box(b*4,top,4,heights[b],facade);
      if(heights[b]>=9) box(4*b+1,top-2,1,2,aerial);
      // Independent, slow fades. A room remains lit for tens of seconds.
      for(int j=top+1;j<floorY;j+=3) {
        // Preserve the original four light cycles and give new floors unique IDs.
        int level=(j-top)/3;
        uint32_t room=uint32_t(level<4 ? b*4+level+1 : 65+b);
        uint32_t seed=room*2654435761u;
        uint32_t cycle=61000+(seed>>16)%37000;
        uint32_t age=(v.townMs%cycle+seed%cycle)%cycle;
        uint32_t on=cycle/4+(seed>>10)%8000;
        float a=ease(progress(age,0,850))*(1-ease(progress(age,on,on+950)));
        // An unlit room belongs to its own building, even mid-fade.
        const Ink window=blend(shade(facade,185),glass[(seed>>5)&1],a);
        dot(windowX(b,j),j,window);
      }
    }
    // Dark foundations provide contact shadows behind the feet.
    for(int x=0;x<64;++x)dot(x,floorY,shade(pixels[floorY*64+x],145));
    pavement(v,sun);
    if(v.trees)street::trees(*this,v.treeMonth?v.treeMonth:v.live.month,v.townMs,v.snowy);
    calendar(v.live,v.outsideTemp);
  }
  void pavement(const View& v,float sun) {
    // Each LED is a capstone in the same kerb the workers stand on.
    // The thin darker return below the cap carries the joints and reflections.
    const int cursor=v.live.second;
    const int sub=v.secondMs;
    const float warm=ease(fminf(1.f,fmaxf(0.f,(sun+6)/18)));
    const Ink stone=blend(0x416680,0x7f7270,warm);
    const Ink front=blend(0x162c42,0x3e3940,warm);
    const Ink lit=blend(0x17bfd7,0xffc867,warm);
    const Ink inset=blend(0x86eeff,0xffedad,warm);
    const Ink tip=blend(0xffcd40,0xfffcf5,warm);
    const float flash=.5f+.5f*cosf(.0062831853f*sub);
    for(int x=0;x<64;++x){
      const int i=x-2;
      const bool joint=i%5==0;
      const bool stop=i<0 || i>=60;
      Ink top=shade(stone,stop?172:joint?194:((i/5)&1)?222:247);
      Ink edge=shade(front,stop?162:joint?125:(i%5==1?315:228));
      if(v.showSeconds && !stop){
        int dist=i-cursor;
        float on=dist<0 ? 1.f : cursor==0 ? 1-ease(progress(sub,0,500)) : 0.f;
        top=blend(top,joint?inset:lit,on*(joint?.98f:((i/5)&1)?.83f:.96f));
        edge=blend(edge,lit,on*(joint?.57f:.075f));
        if(joint && dist>0){top=blend(top,inset,.23f);edge=blend(edge,inset,.11f);}
        if(dist==-1)top=blend(top,inset,.5f*(1-ease(progress(sub,0,680))));
        if(dist==0){
          top=blend(tip,0xffffef,.23f+flash*.57f);
          edge=blend(front,blend(0xff9d12,0xfff7ce,warm),.82f+.18f*flash);
        }
        // Thin moving highlights on the wet stone, never above the kerb.
        if(v.rainGear && dist!=0){
          float shimmer=fmaxf(0,sinf(x*1.72f+v.townMs*.003f)*sinf(x*.41f-v.townMs*.0041f));
          edge=blend(edge,dist<0?inset:0x7eb9e5,(.08f+.32f*on)*shimmer);
          if(abs(dist)==1)edge=blend(edge,tip,.24f);
        }
      }
      dot(x,floorY+1,top);
      dot(x,floorY+2,edge);
    }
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
  // Draw the beam on the buildings before the rails, hands and loads.
  // Screen blending keeps each existing colour channel at least as bright.
  void torchBeam(const Pose& p,WalkGear gear,bool loaded) {
    const int start=gear.lensX(p.x,p.face,loaded);
    for(int dx=1;dx<=11;++dx){
      int col=start+dx*p.face;
      if(unsigned(col)>=64)continue;
      int axis=dx*(loaded?5:3),width=10+2*dx;
      for(int dy=-1;dy<=7;++dy) {
        int y=WalkGear::lensY(loaded)+dy;
        int spread=width-abs(10*dy-axis);
        if(spread<=0 || y>floorY)continue;
        int power=(12-dx)*gear.light*5*spread/width;
        auto& bg=pixels[y*64+col];
        auto add=[&](int bit,int gain){
          return (((255-((bg>>bit)&255))*gain+127)/255)<<bit;
        };
        bg+=add(16,power)+add(8,3*power/4)+add(0,power/4);
      }
    }
  }
  // Draw only the moving pixels. The near boot crosses over the far
  // boot, then the vest hides the far arm as it passes behind the body.
  void walkLegs(int x,int feet,int face,const Footfall& stride){
    for(bool front:{false,true}){
      auto f=stride.foot(front);
      int heel=x+face*f.heel,knee=x+face*f.knee,base=feet-f.lift;
      Ink denim=front?0x288bee:0x1552a8;
      dot(x,feet-2,denim);
      dot(knee,feet-2,denim);
      if(f.lift)box(std::min(knee,heel),feet-2,abs(knee-heel)+1,1,denim);
      dot(heel,base-1,front?0x3f9ff6:0x2466bd);
      dot(heel,base,front?0x94acbf:0x627f9d);
      dot(heel+face,base,front?0xd4e7ef:0x92adbf);
    }
  }
  void swingArm(int x,int feet,int face,const Footfall& stride,bool front){
    const int swing=stride.foot(true).swing;
    int at=front?swing:-swing;
    if(!front && abs(at)<2)return;
    int end=feet-2-(stride.brisk?at>0:abs(at)>=2);
    int elbow=at/2-(stride.brisk?1+(at<0):int(at<1));
    if(!front && !stride.brisk)at+=at>0?1:-1;
    // Both arm sections are at most three pixels wide and one row high.
    auto limb=[&](int a,int y,int b,int z,Ink ink){
      int n=std::max(1,abs(b-a));
      for(int i=0;i<=n;++i)
        dot(x+face*(a+(b-a)*i/n),y+((z-y)*i+n/2)/n,ink);
    };
    limb(0,feet-4,elbow,feet-3,front?0xfe7321:0xb34820);
    limb(elbow,feet-3,at,end,front?0xff8622:0xb44f24);
    dot(x+face*at,end,front?0xfff1d0:0xffc48e);
  }
  void worker(int x,int feet,int face,int step,bool climb,bool lift,
              Gesture gesture=Gesture::Still,bool rainGear=false,Persona person=Persona::Builder,
              WalkGear gear={},bool walking=false,int propSide=0) {
    if(lift && gesture!=Gesture::Blink)gesture=Gesture::Still;
    const int y=feet-9+gear.crouch;
    const Ink skin=0xffbd8a,blue=0x2189ed;
    const auto& hat=hats[unsigned(person)];
    walking=walking && !climb && !gear.crouch && feet==floorY;
    const Footfall stride(x,face,person);
    const int lean=gear.headShift(face,person,walking);
    const bool swing=walking && !lift && !gear.light && !propSide;
    // Transparent sprite: paint only occupied pixels over the existing scene.
    // Boots and moving blue dungarees
    if(walking){
      walkLegs(x,feet,face,stride);
      if(swing)swingArm(x+lean,feet,face,stride,false);
    }else for(int s:{-1,1}) {
      int boot=feet-(step*s>0?1:0);
      int foot=x+s*(step && !climb?2:1);
      box(foot,y+7,1,boot-y-7,blue);
      box(foot-(face<0),boot,2,1,0x7f9cae);
    }
    box(x-1,y+5,3,3,blue);
    const int shoulder=x+gear.shoulder();
    box(shoulder-2,y+5,5,1,0xff6627);box(x-1,y+6,3,1,0xffd849);
    if(lift && gear.lean)dot(x-2*gear.shoulder(),y+5,0xff6226);
    if(swing)swingArm(x+lean,feet,face,stride,true);
    else for(int s:{-1,1}) {
      if(gear.light && !lift && s==face){
        dot(shoulder+3*s,y+5,0xffecd4);
        box(shoulder+4*s,y+4,1,2,0x59748e);
        continue;
      }
      int offset=walking ? (s==propSide?0:stride.foot(true).swing*s*face/2) : step*s;
      int hand=lift?y+2:climb?y+4+step*s:y+6+offset;
      const int arm=(lift?x:shoulder)+3*s;
      box(arm,hand<y+5?hand:y+5,1,1+abs(hand-y-5),0xff6226);
      dot(arm,hand,0xffecd4);
    }
    const int lens=gear.lensX(x,face,lift);
    x+=lean;
    const bool nap=gesture==Gesture::Nap;
    const int head=y+nap;
    box(x-2,head+3,5,2,0x9d4827);
    box(x-1+face,head+3,3,2,skin);
    if(gesture!=Gesture::Blink && gesture!=Gesture::Yawn && !nap)
      dot(x+face,head+3,0x1c151b);
    box(x-1,head,3,1,hat.crown);box(x-2,head+1,5,1,hat.shell);
    dot(x-(walking?face:1),head+1,hat.crown);box(x-3,head+2,7,1,hat.brim);
    // When folded only the striped band remains on the hard hat itself.
    if(rainGear)for(int s:{-1,1}){
      dot(x+s,head+1,0xfff3dd);
      dot(x+2*s,head+1,0xed4655);
    }
    if(gear.light)box(lens,gear.lensY(lift)-1,1,2,0xfff3a5);
    if(gesture>=Gesture::Elbow && gesture<=Gesture::Scratch){
      int hand=gesture==Gesture::Elbow?3:gesture==Gesture::Brim?2:1;
      int elbow=x+3*face;
      box(elbow,y+hand,1,6-hand,0xff6327);
      box(elbow,y+hand,1,2,0xfff2d3);
      if(hand==1)dot(elbow-face,y+hand,0xfff2d3);
    }else if(gesture==Gesture::Wave || gesture==Gesture::Salute){
      // The outside glove swings over the brim while one hand holds the rail.
      int hand=x+3*face;
      box(hand,y+1,1,5,0xff6327);
      if(gesture==Gesture::Wave){
        box(hand,y-1,1,3,0xfff2d3);
        dot(hand-face,y,0xfff2d3);
      }else{
        box(hand-face,y,1,2,0xfff2d3);
        dot(hand,y+1,0xfff2d3);
      }
    }else if(gesture==Gesture::Cup || gesture==Gesture::Sip){
      // White rim, red mug and supporting glove, all inside the rails.
      const int top=y+(gesture==Gesture::Sip?4:5);
      for(int s:{1,2}){
        dot(x+s*face,top,0xffffff);
        box(x+s*face,top+1,1,2,0xee2352);
      }
      box(x+3*face,top+1,1,2,0xffecd4);
    }else if(gesture==Gesture::Yawn){
      dot(x+face,y+4,0x963c41);
      box(x+3*face,y+4,1,2,0xff6327);
      box(x+2*face,y+4,1,2,0xffecd4);
    }else if(nap && climb && y-2>offY[0]+1){
      // A tiny Z fits above a nodding head except at the top bar or
      // under a street umbrella.
      for(int h:{y-2,y})box(x-1-face,h,3,1,0x7ad4ff);
      dot(x-face,y-1,0x7ad4ff);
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
  // The carrier remains responsible for this exact bar. Draw it once,
  // including the bounce, the crouch and the two-handed lift.
  void retrieve(const Pose& p,Ink ink,Persona person,bool rain) {
    const int age=p.spill;
    const float fall=progress(age,35,410),bounce=progress(age,410,660);
    const float lift=ease(progress(age,945,1510));
    const float bend=ease(progress(age,665,905))*(1-ease(progress(age,970,1270)));
    const int dir=p.x<=9?1:p.x>=54?-1:p.face;
    int sx=p.x+dir*mix(0,4,ease(fall)*(1-lift));
    int sy=floorY-11+mix(0,10,fall*fall)-mix(0,2,4*bounce*(1-bounce))-mix(0,10,lift);
    float tilt=dir*(1.15f*fall*(1-fall)-.4f*bounce*(1-bounce));
    if(sy>=floorY-2)tilt=0;
    const int crouch=mix(0,2,bend);
    bool holding=age<70 || age>=900;
    worker(p.x,floorY,dir,0,false,holding,age>480 && age<570?Gesture::Blink:Gesture::Still,
           rain,person,{dir*(crouch>0),0,crouch});
    if(age>=445 && age<745){
      int x=p.x-dir*2;
      box(x,floorY-14,1,3,0xffd544);
      dot(x,floorY-10,0xfff8b8);
    }
    if(age>=410 && age<605){
      int d=6+(age-410)/80;
      for(int sign:{-1,1})dot(sx+sign*d,floorY-2-(d-6),0xffcf70);
    }
    load(sx,sy,tilt,ink);
    if(age<70 || age>1450){overhead(p);return;}
    if(age<720)return;
    int grip=mix(floorY-3,sy+1,ease(progress(age,720,925)));
    for(int side:{-1,1}){
      int arm=p.x+side*3,hand=sx+side*3;
      box(arm,std::min(grip,floorY-4+crouch),1,abs(grip-(floorY-4+crouch))+1,0xff6d24);
      box(std::min(arm,hand),grip,abs(hand-arm)+1,1,0xff832a);
      dot(hand,grip,0xfff2d3);
    }
  }
  void crewScene(const Plan& plan,const View& v) {
    const int t=v.phase;
    if(!plan.count || t<0 || t>=end)return;
    const auto color=[&](int digit){return digit<2?v.hour:v.minute;};
    Pose people[8]{};
    bool working[8]{},carrying[8]{};
    int arms[8]{},hands[8]{},extend[8]{};
    WalkGear gear[16]{};
    const bool walking=plan.lively && !plan.concert && (v.gust || v.lanterns);
    const bool out=t>=turn;
    auto prepare=[&](int role,const Pose& p,int footAt,bool loaded){
      // Fade the beam over the last four steps before reaching the job.
      // The zero-step frame in a normal stride still needs the light.
      if(p.spill>=0)return;
      const int steps=-Plan::pixelsFromFoot(plan.roadTime(role,t),footAt);
      if(steps<=0 || p.x<=-8 || p.x>=71)return;
      auto& g=gear[role];
      g.lean=v.gust*(steps>=3 && !loaded?2:1);
      if(!v.lanterns)return;
      g.light=steps>4?4:steps;
      if(p.x+8<g.light)g.light=p.x+8;
      if(71-p.x<g.light)g.light=71-p.x;
      torchBeam(p,g,loaded);
    };
    for(int i=0;i<plan.count;++i){
      const auto& j=plan.crew[i];
      people[i]=plan.pose(j,t);
      const auto& p=people[i];
      if(walking)prepare(i,p,j.footAt[out],plan.stock(i,t)!=0);
      if(v.rainGear && !p.dancing && !p.climbing &&
          (t<plan.begin || t>=turn || (plan.lively && !plan.concert && t<j.footAt[0])) && !plan.stock(i,t))
        canopy(p.x+gear[i].headShift(p.face,plan.persona(2*j.digit+j.level),p.walking),
               abs(j.x()-p.x),j.level!=0);
    }
    if(v.rainGear || walking)for(int i=0;i<plan.total;++i){
      const auto& m=plan.moves[i];
      if(m.porter<0)continue;
      int freeMs=m.supply()?t-m.stop:m.start-t;
      auto p=plan.porter(m,t);
      int role=Plan::porterId(m);
      if(walking)prepare(role,p,plan.queue[m.digit].footAt[out],m.supply()!=out);
      if(v.rainGear && freeMs>0 && !p.dancing)
        canopy(p.x+gear[role].headShift(p.face,plan.persona(role),p.walking),freeMs/65,m.porter==0);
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
      if(!p.emptyTrip && p.spill<0 && plan.stock(i,t)){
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
      if(loaded && p.spill>=0){
        retrieve(p,color(m.digit),plan.persona(Plan::porterId(m)),v.rainGear);
        continue;
      }
      bool handing=t>=m.start && t<m.stop && m.delivery(t)<.36f;
      if(loaded)segment(p.x,p.feet-11,false,color(m.digit));
      if(handing)p.face=m.side();
      worker(p.x,p.feet,p.face,p.step,false,loaded || handing,p.gesture,v.rainGear,
             plan.persona(Plan::porterId(m)),gear[Plan::porterId(m)],p.walking);
      if(loaded)overhead(p);
      if(handing && m.delivery(t)>.12f)reach(p.x,p.feet,p.face,floorY-7);
    }
    struct Bar {int x,y;float angle;};
    Bar inFront[8]{};
    bool foreground[8]{};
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
          int sparkY=offY[m.dst]-2-drift;
          if(sparkY>=digitTop-1)dot(origin+offX[m.dst]+sign*(2+drift),sparkY,0xfff49e);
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
      const bool varied=plan.lively && !plan.concert;
      const bool left=plan.crew[m.giver].leftIn;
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
        Bar held{x,floorY-11,0},shared{rail,floorY-12,rightAngle};
        Bar bottom{rail,plan.crew[low].feet()-5,rightAngle},slot=m.supply()?to:from;
        if(z<.16f)bar=between(held,shared,z/.16f);
        else if(z<.23f)bar=shared;
        else if(z<.36f)bar=between(shared,bottom,(z-.23f)/.13f);
        else if(!upstairs)bar=between(bottom,slot,(z-.36f)/.64f);
        else {
          float f=(z-.36f)/.64f;
          Bar top{rail,plan.crew[high].feet()-5,rightAngle};
          float approach=Move::approach(f);
          int middle=(top.y+bottom.y)/2;
          bar={rail,mix(f<.5f?bottom.y:top.y,middle,approach),rightAngle};
          if(f>.80f)bar=between(top,slot,(f-.80f)/.20f);
          people[high].face=people[low].face=side;
          if(f<.56f)grip(low,side,mix(bottom.y,middle+2,approach));
          if(f>=.44f)grip(high,side,mix(top.y,middle-2,approach));
        }
        if(z>=.14f && (z<.36f || !upstairs)){
          float raised=ease(progress(int(z*1000),230,360));
          grip(low,side,mix(shared.y-4,bottom.y,raised));
        }
        if(z>=.16f && z<=(upstairs?.87f:.36f)){
          railSide=side;shine=1.f-(z-.16f)/(upstairs?.71f:.20f);
        }
      }else if(!m.pass()) {
        Bar held{x,a.feet-11,0};
        if(m.topTurn() || m.toTop() || m.middleTurn() || m.toBottom()){
          // A corner piece can swing on the near end or turn in the
          // worker's hands. Both arrive in exactly the same socket.
          const bool outward=m.topTurn() || m.middleTurn();
          Bar flat=outward?from:to,post=outward?to:from;
          int dx=post.x<flat.x?-1:1,dy=post.y<flat.y?-1:1;
          float p=outward?u:1-u;
          if(varied && left!=(dx<0)){
            post.angle=dx*dy*rightAngle;
            bar=between(flat,post,p);
          }else{
            float f=ease(p),angle=f*rightAngle;
            bar={post.x-dx*int(lroundf(5*cosf(angle))),
                 flat.y+dy*int(lroundf(5*sinf(angle)+f)),-dx*dy*angle};
          }
        } else if(m.slide() || (m.lowerSlide() && varied && left)){
          bar=between(from,to,u);
        } else if(m.spare() && varied && (m.src==scene::E || m.dst==scene::E)){
          // For a single left post, swing out first or turn above
          // the helmet first. Reverse the same grip when collecting it.
          Bar post=m.supply()?to:from;
          float f=ease(m.delivery(t));
          float shift=left?1-(1-f)*(1-f):f*f;
          bar={mix(held.x,post.x,shift),mix(held.y,post.y,f),(left?-1:1)*rightAngle*f};
        } else if(m.spare())bar=between(from,to,u);
        else bar=u<.5f?between(from,held,u*2):between(held,to,2*u-1);
        working[m.giver]=true;
        if(bar.y==held.y && bar.x==x)carrying[m.giver]=true;
        a.face=bar.x<x?-1:1;
      } else {
        const int side=m.side(),rail=x+side*5;
        float approach=Move::approach(u);
        int middle=(plan.crew[m.giver].feet()+plan.crew[m.taker].feet())/2-5;
        Bar start{rail,plan.crew[m.giver].feet()-5,rightAngle};
        Bar finish{rail,plan.crew[m.taker].feet()-5,rightAngle};
        // On 9 -> 0 turn the crosspiece down into the empty left bay.
        // Keep it below the fixed upper post and pass it only once.
        const bool down=m.src==scene::G && m.dst==scene::E;
        if(down){
          float tip=varied && !left?-1.f:1.f;
          start={rail+2,from.y+2,tip*rightAngle};
          finish={rail,to.y,tip*rightAngle};
          to.angle=finish.angle;
        }
        if(u<.20f)bar=between(from,start,u/.20f);
        else if(u>.80f)bar=between(finish,to,(u-.80f)/.20f);
        else {
          const Bar& endPoint=u<.5f?start:finish;
          bar={mix(endPoint.x,rail,approach),mix(endPoint.y,middle,approach),rightAngle};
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
      if(!m.spare() && !m.across() && !m.pass()){
        inFront[m.giver]=bar;
        foreground[m.giver]=true;
      }else load(bar.x,bar.y,bar.angle,c);
      if(railSide) {
        for(int y=bar.y-4;y<=bar.y+4;++y)dot(bar.x+railSide,y,shade(c,90));
        dot(bar.x,bar.y-5,0xfffcde);dot(bar.x,bar.y+5,0xfffcde);
        dot(bar.x,bar.y+mix(-4,4,shine),0xffffff);
      }
    }
    for(int i=0;i<plan.count;++i){
      const auto& p=people[i];
      if(p.dancing)continue;
      const auto& j=plan.crew[i];
      if(p.spill>=0){
        retrieve(p,color(j.digit),plan.persona(2*j.digit+j.level),v.rainGear);
        continue;
      }
      worker(p.x,p.feet,p.face,p.step,p.climbing,working[i],p.gesture,v.rainGear,
             plan.persona(2*j.digit+j.level),gear[i],p.walking);
      if(carrying[i])overhead(p);
      if(arms[i]){
        reach(p.x,p.feet,arms[i],hands[i]);
        for(int k=4;k<=extend[i];++k)dot(p.x+k*arms[i],hands[i],k==extend[i]?0xfff2d3:0xff9139);
      }
      if(foreground[i]){
        auto post=inFront[i];
        load(post.x,post.y,post.angle,color(j.digit));
        const int gripX=post.x+int(lroundf(2*cosf(post.angle)))+(post.x<p.x?1:-1);
        dot(gripX,post.y+2,0xfff2d3);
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
    if(v.hour && v.minute) for(int y:{offY[1],offY[2]})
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
constexpr int demoLength=end+3450;
inline void demo(View& v,int ms,const Clock* date=nullptr) {
  v.demo=true;v.townMs=ms;
  v.before={20,59,59,0,0,0}; v.after={21,0,0,0,0,0};
  v.phase=ms-1600;
  v.live=v.phase<turn?v.before:v.after;
  if(date) {
    v.live.day=date->day;v.live.month=date->month;v.live.dow=date->dow;
  }
  v.live.second=(arrive+v.phase)/1000%60;
  v.secondMs=(arrive+v.phase)%1000;
  if(v.phase>=end || v.phase<0) {
    v.before=v.after=v.live;
    v.phase=-1;
  }
}
template<class LocalClock>
inline void realTime(View& v,int64_t sec,int ms,bool animate,LocalClock local) {
  v.demo=false;v.townMs=animate?uint32_t(sec*1000+ms):0;
  v.secondMs=animate?ms:700;
  v.edgeMs=0;
  v.live=v.before=v.after=local(sec);
  int pos=v.live.second*1000+ms;
  v.phase=-1;
  if(!animate) return;
  int pad=v.drops && v.lively?Plan::recoveryMs:0;
  if(pos>=arrive-pad) {
    v.phase=std::max(0,pos-arrive);
    v.edgeMs=pos-arrive-v.phase;
    v.after=local(sec+(60-v.live.second));
  } else if(pos<end-turn+pad) {
    v.phase=std::min(end-1,pos+turn);
    v.edgeMs=pos+turn-v.phase;
    v.before=local(sec-v.live.second-1);
  }
  if(v.edgeMs && Plan(v).slip[v.edgeMs>0].role<0){
    v.before=v.after=v.live;
    v.phase=-1;v.edgeMs=0;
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
