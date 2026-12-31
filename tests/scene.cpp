#include "Crew64.hpp"
#include <cassert>
#include <ctime>
#include <algorithm>
#include <cstring>

using namespace crew;
static Clock local(int64_t epoch) {
  time_t raw=epoch;
  tm z{};
  localtime_r(&raw,&z);
  return {z.tm_hour,z.tm_min,z.tm_sec,z.tm_mday,z.tm_mon+1,z.tm_wday};
}
static time_t stamp(int month,int day,int hour,int minute) {
  tm t{};
  t.tm_year=126; t.tm_mon=month-1;t.tm_mday=day;t.tm_hour=hour;t.tm_min=minute;
  return timegm(&t);
}
// Count each bar once, even when two people share it in mid-air.
// Check both body and overhead load clearances while turning onto a ladder.
static void checkFrame(const Plan& p,int t) {
  struct Actor {Pose pos;int stock;};
  Actor actors[16]{};
  int busy[8]{},initial=0,current=0,count=p.count;
  for(int d=0;d<4;++d) {
    initial+=__builtin_popcount(p.from.digits[d]);
    current+=__builtin_popcount(p.mask(d,t));
  }
  for(int i=0;i<p.count;++i){
    actors[i]={p.pose(p.crew[i],t),p.stock(i,t)};
  }
  for(int i=0;i<p.total;++i){
    const auto& m=p.moves[i];
    initial+=m.supply();
    bool active=t>=m.start && t<m.stop;
    if(active) {
      ++current;
      ++busy[m.giver];
      if(m.giver!=m.taker)++busy[m.taker];
      if(m.porter>=0 && !p.crew[m.giver].level)++busy[p.workers[m.digit][1]];
    }
    if(m.porter>=0){
      const Pose pos=p.porter(m,t);
      assert(pos.feet==floorY && !pos.climbing);
      if(active)assert(pos.x==p.crew[m.giver].x());
      bool laden=m.supply()?t<m.start:t>=m.stop;
      assert(count<16);
      actors[count++]={pos,laden};
    }
  }
  for(int i=0;i<count;++i){
    const auto& a=actors[i];
    if(i<p.count)assert(busy[i]+a.stock<=1);
    current+=a.stock;
    if(t==0 || t==end)assert(a.pos.x<-5 || a.pos.x>68);
    for(int k=0;k<i;++k){
      const auto& b=actors[k];
      int dx=abs(a.pos.x-b.pos.x),dy=abs(a.pos.feet-b.pos.feet);
      assert(dx>=7 || dy>=10);
      if(a.stock && b.stock)assert(dx>=11 || dy>=3);
      if((a.pos.feet>b.pos.feet?a:b).stock)assert(dx>=9 || dy>=14);
    }
  }
  assert(current==initial);
}
static void checkFaces(const View& v) {
  auto a=scene::format(v.before.hour,v.before.minute);
  auto b=scene::format(v.after.hour,v.after.minute);
  Plan p(v);
  int used[4]{},removed[4]{},added[4]{},porters[4]{};
  for(int d=0;d<4;++d) {
    assert(p.mask(d,0)==a.digits[d]);
    assert(p.mask(d,turn)==b.digits[d]);
  }
  assert(p.count>=1 && p.count<=8);
  for(int i=0;i<p.count;++i){
    const Climber& j=p.crew[i];
    assert(j.x()==digitX[j.digit]+6);
    assert(!(used[j.digit]&(1<<j.level)));
    used[j.digit]|=1<<j.level;
    assert(p.workers[j.digit][j.level]==i);
    // Independent jobs can begin while another worker is on the way.
    assert(p.pose(j,p.firstTask(i)).feet==j.feet() && p.pose(j,turn).feet==j.feet());
    assert(p.pose(j,0).x<-3 || p.pose(j,0).x>66);
    if(i && p.crew[i-1].digit==j.digit){
      const auto& leader=p.crew[i-1];
      assert(leader.level==0 && j.level==1 && leader.x()==j.x());
      for(bool out:{false,true})assert(leader.footAt[out]+14*Plan::stepMs<j.footAt[out]);
      assert(leader.feet()+15<=j.feet());
    }
  }
  for(int k=0;k<p.total;++k){
    auto m=p.moves[k];
    int d=m.digit,e=m.other;
    assert(unsigned(d)<4 && unsigned(e)<4);
    assert(unsigned(m.giver)<unsigned(p.count) && unsigned(m.taker)<unsigned(p.count));
    assert(m.src>=0 || m.dst>=0);
    assert(m.start>=p.begin && m.stop<=turn && m.stop-m.start>=450);
    assert(p.crew[m.giver].digit==d && p.crew[m.taker].digit==e);
    assert(m.across()==(k<p.bridges));
    if(m.across()){
      assert(d/2!=e/2 && !m.spare() && m.porter<0);
      assert(tier(m.src)==1 && tier(m.dst)==1);
      const auto& giver=p.crew[m.giver];const auto& taker=p.crew[m.taker];
      for(int ratio:{0,17,29,45,50,55,71,83,100}){
        int t=m.start+(m.stop-m.start)*ratio/100;
        auto left=p.pose(giver,t),right=p.pose(taker,t);
        if(ratio>=29 && ratio<=71)assert(left.feet==floorY && right.feet==floorY);
        if(ratio>=45 && ratio<=55)assert(abs(left.x-right.x)==17);
        if(ratio==17 || ratio==83)assert(left.feet<floorY && left.feet>giver.feet());
        if(ratio==50){
          View mid=v;mid.phase=t;Canvas frame;frame.draw(mid);
          constexpr int row=(floorY-5)*64;
          for(int x=27;x<=37;++x)assert(frame.pixels[row+x]);
          assert(frame.pixels[row+27]==0xfff2d3 && frame.pixels[row+36]==0xfff2d3);
        }
      }
    }
    if(m.porter>=0){
      assert(m.spare() && m.porter<p.helpers[d] && (used[d]&2));
      assert(!(porters[d]&(1<<m.porter)));
      porters[d]|=1<<m.porter;
      const auto& lower=p.crew[p.workers[d][1]];
      View relay=v;
      relay.phase=m.start+(m.stop-m.start)*(m.supply()?19:81)/100;
      assert(p.pose(lower,relay.phase).feet==lower.feet()+3);
      Canvas frame;frame.draw(relay);
      int hand=lower.x()+4*m.side();
      assert(frame.pixels[(floorY-16)*64+hand]==0xfff2d3);
      assert(frame.pixels[(floorY-7)*64+hand]==0xfff2d3);
      for(int y=floorY-17;y<=floorY-7;++y)assert(frame.pixels[y*64+hand+m.side()]);
    }
    if(m.src>=0) {
      assert(tier(m.src)==p.crew[m.giver].level);
      int bit=1<<m.src;
      assert(!(removed[d]&bit) && (p.mask(d,m.start-1)&bit) && !(p.mask(d,m.start)&bit));
      removed[d]|=bit;
    }
    if(m.dst>=0) {
      assert(tier(m.dst)==p.crew[m.taker].level);
      int bit=1<<m.dst;
      assert(!(added[e]&bit) && !(p.mask(e,m.stop-1)&bit) && (p.mask(e,m.stop)&bit));
      added[e]|=bit;
    }
    // Occupancy can change precisely between screen refreshes.
    for(int t:{m.start-1,int(m.start),m.stop-1,int(m.stop)})checkFrame(p,t);
    if(m.pass()){
      assert(m.src>=0 && m.dst>=0 && used[d]==3);
      View mid=v;mid.phase=(m.start+m.stop)/2;
      Canvas f; f.draw(mid);
      int shift=p.crew[m.giver].high?6:4;
      auto pixel=[&](int side,int row){return f.pixels[64*(row-shift)+digitX[d]+6+m.side()*side];};
      // The upper worker steps down, the lower one climbs up. They share
      // the bar briefly, without overlapping or carrying any spare stock.
      int top=std::min(m.giver,m.taker),bottom=std::max(m.giver,m.taker);
      assert(p.pose(p.crew[top],mid.phase).feet==31-shift);
      assert(p.pose(p.crew[bottom],mid.phase).feet==42-shift);
      assert(pixel(4,29)==0xfff2d3 && pixel(4,33)==0xfff2d3);
      assert(pixel(5,26)==0xfffcde && pixel(5,36)==0xfffcde);
      for(int y=26;y<=36;++y)assert(pixel(5,y));
      for(int t=m.start;t<=m.stop;t+=50){
        auto upper=p.pose(p.crew[top],t),lower=p.pose(p.crew[bottom],t);
        assert(upper.x==lower.x && lower.feet-upper.feet>=11);
        assert(upper.feet-(28-shift)==(45-shift)-lower.feet);
        assert(upper.feet>=28-shift && lower.feet<=45-shift);
        assert(!p.stock(top,t) && !p.stock(bottom,t));
        if(t==m.start || t==m.stop)assert(upper.feet==28-shift && lower.feet==45-shift);
        if(t>m.start)assert(abs(upper.feet-p.pose(p.crew[top],t-50).feet)<=1);
      }
    }
  }
  for(int d=0;d<4;++d){
    assert(p.helpers[d]>=0 && p.helpers[d]<=2 && porters[d]==(1<<p.helpers[d])-1);
    int changed=a.digits[d]^b.digits[d];
    assert(used[d]==(int(bool(changed&upperMask))+2*int(bool(changed&lowerMask))));
    assert(removed[d]==(a.digits[d]&~b.digits[d]));
    assert(added[d]==(b.digits[d]&~a.digits[d]));
  }
  // Check all screen frames plus both sides of each travel step, even
  // when independent arrivals fall in between two screen refreshes.
  for(int t=0;t<=end;t+=50)checkFrame(p,t);
  for(bool out:{false,true}){
    auto travel=[&](int foot,int x,int side,int climb){
      for(int s=-abs(x-(side>0?-8:71));s<=climb;++s){
        int t=foot+s*Plan::stepMs;
        assert(t>=0 && t<=(out?end-turn:turn));
        checkFrame(p,out?end-t:t);
        if(t)checkFrame(p,out?end-t+1:t-1);
      }
    };
    for(int i=0;i<p.count;i++){
      const auto& j=p.crew[i];
      travel(j.footAt[out],j.x(),j.side(out),floorY-j.feet());
    }
    for(int d=0;d<4;d++)for(int k=0;k<p.helpers[d];k++){
      auto& q=p.queue[d];
      int x=Plan::home(d)+(p.queueAdvance(d,out?end:0)-k*queueGap)*q.step;
      travel(q.footAt[out],x,q.side[out][k],0);
    }
  }
}
static void checkTransparency() {
  // An independent silhouette mask on a unique colour at each background pixel.
  Canvas under;
  for(int n=0;n<4096;++n) under.pixels[n]=0xa00000+n;
  for(int face:{-1,1}) for(int step:{-1,0,1}) for(bool climb:{false,true})
  for(bool lift:{false,true}) for(int center:{0,31,63}) {
    Canvas over=under;
    over.worker(center,29,face,step,climb,lift);
    for(int row=0;row<64;++row) for(int col=0;col<64;++col) {
      int dx=col-center,y=row-20;
      bool occupied=(y==0 && abs(dx)<=1) || (y==1 && abs(dx)<=2) ||
                    (y==2 && abs(dx)<=3) || (y>=3 && y<=5 && abs(dx)<=2) ||
                    (y>=6 && y<=7 && abs(dx)<=1);
      for(int s:{-1,1}){
        int hand=lift?2:(climb?4:6)+step*s;
        int shoeY=9-(step*s>0),leg=s*(step && !climb?2:1);
        occupied|=dx==s*3 && y>=std::min(hand,5) && y<=std::max(hand,5);
        occupied|=dx==leg && y>=7 && y<shoeY;
        occupied|=y==shoeY && (dx==leg || dx==leg+face);
      }
      int n=row*64+col;
      assert((under.pixels[n]!=over.pixels[n])==occupied);
    }
  }
  puts("72 worker silhouettes verified over a patterned background, including both edges");
}
static bool clearHeader(const Canvas& expected,const Canvas& actual) {
  for(int i=0;i<digitTop*64;++i)if(expected.pixels[i]!=actual.pixels[i]){
    // The top bar can produce an installation spark one row above its bevel.
    if(i/64!=digitTop-1 || actual.pixels[i]!=0xfff49e)return false;
  }
  return true;
}
static void checkCalendar(){
  Canvas expected,actual;
  const Clock sun={20,59,59,27,12,0};
  expected.calendar(sun);
  const auto same=[&](){
    return clearHeader(expected,actual);
  };
  for(int ms=0;ms<demoLength;ms+=50){
    View v;demo(v,ms,&sun);actual.draw(v);
    assert(same());
  }
  const auto sunday=stamp(12,27,0,0);
  for(int second=0;second<60;++second){
    View v;realTime(v,sunday+second,100,true,local);actual.draw(v);
    assert(same());
  }
  const auto midnight=stamp(12,27,23,0);
  View v;realTime(v,midnight-1,999,true,local);actual.draw(v);
  assert(same());
  realTime(v,midnight,0,true,local);actual.draw(v);
  assert(!same());
  assert(v.live.dow==1 && v.live.day==28);
  expected=Canvas{};expected.calendar({0,0,0,28,12,1});assert(same());
  demo(v,0);actual.draw(v);assert(!same() && v.live.day==0);
  puts("Calendar stable across all preview frames, 60 real seconds and Prague midnight OK");
}
static void checkCity() {
  Canvas base,other;
  View v; base.draw(v);
  int first=0,last=0;
  bool seen[4096]{};
  for(unsigned ms=100;ms<=120000;ms+=100) {
    v.townMs=ms;other.draw(v);
    for(int i=0;i<4096;++i)if(base.pixels[i]!=other.pixels[i]){
      int row=i/64,b=(i%64)/4;
      int firstRoom=floorY+2-skylineHeights[b];
      assert(row>=firstRoom && row<floorY && (row-firstRoom)%3==0);
      assert(i%64==windowX(b,row));
      if(!seen[i]){seen[i]=true;++first;}
      if((base.pixels[i]>>16)>120 && (other.pixels[i]>>16)<40)++last;
    }
  }
  assert(first==40 && last>0);
  printf("%d windows confirmed with independent light cycles\n",first);
}
static void checkContrast() {
  // Compare emitted BCM weights rather than RGB inputs. The lowest night
  // setting used to collapse both old facade colours to black.
  Canvas town;
  town.backdrop(View{});
  auto slots=[](Ink c){
    return (Ink(curve.weight[c>>16])<<16) | (Ink(curve.weight[(c>>8)&255])<<8) | curve.weight[c&255];
  };
  for(int n=1;n<=10;++n) {
    auto level=brightness(n/10.f);
    Ink last=0;
    for(int b=0;b<16;++b) {
      Ink current=slots(level.apply(town.pixels[64*(floorY-1)+4*b]));
      assert(current && current!=last);
      last=current;
    }
    for(Ink color:{frost,honey,0x3346ffu,0x2bff6eu,0xff0000u,0x0000ffu}) {
      auto peak=[&](Ink c){
        Ink v=slots(level.apply(c));
        return std::max({v>>16,(v>>8)&255,v&255});
      };
      for(bool vertical:{false,true}) {
        Canvas bar;
        bar.segment(32,32,vertical,color);
        const int center=32*64+32,across=vertical?1:64;
        assert(bar.pixels[center]==color);
        int ridge=peak(color),lit=peak(bar.pixels[center-across]),shadow=peak(bar.pixels[center+across]);
        assert(shadow>0 && shadow<lit && 2*lit<ridge);
        if(n==10)assert(ridge==65 && lit==21 && shadow==8);
      }
    }
  }
  for(int deg:{-87,-3,3,87}) {
    Canvas bar;
    bar.load(32,32,deg*(3.14159265f/180.f),frost);
    int across=abs(deg)>45?1:64;
    assert(bar.pixels[32*64+32-across]>bar.pixels[32*64+32+across]);
  }
  puts("Distinct neighbouring buildings and three bar tones down to 0.1% OK");
}
static void checkLevels() {
  constexpr int a=22*3600,b=8*3600;
  for(int i=0;i<86400;++i){
    assert(nightAt(i,a,b)==(i>=a || i<b));
    assert(nightAt(i,b+61,a+47)==(i>=b+61 && i<a+47));
    assert(!nightAt(i,a,a));
  }
  assert(brightness(4).driver==10 && brightness(22).driver==56);
  assert(brightness(100).driver==255 && brightness(0).driver>0);
  for(int channel=0;channel<256;++channel) {
    int prev=0;
    for(int n=1;n<=10;++n){
      auto level=brightness(n/10.f);
      auto scaled=level.apply(channel*0x010101);
      int c=scaled&255;
      assert(level.driver==3 && scaled==Ink(c*0x010101));
      assert(c>=prev && c<=channel && (n<10 || c==channel));
      assert(abs(curve.weight[c]*10-curve.weight[channel]*n)<=15);
      prev=c;
    }
  }
  assert(curve.weight[255]==65 && curve.weight[brightness(.1f).apply(255)]==7);
  puts("Night intervals, midnight, equal boundaries, calibrated 0.1-100% dimming OK");
}
static void checkTeams(){
  View v;demo(v,7700);
  Plan preview(v);
  assert(preview.count==6 && preview.bridges==1);
  assert(preview.moves[0].digit==1 && preview.moves[0].other==2);
  v.before={9,59,59};v.after={10,0,0};
  Plan relay(v);assert(relay.bridges==1);
  assert(relay.moves[0].digit==0 && relay.moves[0].other==2);
  for(int h:{0,3,6,8,9,10,13,16,18,20}){
    v.before={h,59,59};v.after={h+1,0,0};
    checkFaces(v);std::swap(v.before,v.after);
    Plan reversed(v);
    assert(reversed.bridges==1 && reversed.moves[0].digit==2);
    checkFaces(v);
    for(int t=0;t<end;t+=50){v.phase=t;Canvas f;f.draw(v);}
  }
  v.before={12,29,59};v.after={12,30,0};
  Plan swap(v);assert(!swap.bridges && swap.total==2);
  for(int i=0;i<swap.total;++i)assert(!swap.moves[i].spare());
  // Two ground runners at 19:09 -> 19:10. One waits at x=54, just
  // beside the other ladder at x=56. The loaded runner must leave first.
  View nearby;nearby.phase=0;
  nearby.before={19,9,59,1,12,2};nearby.after={19,10,0,1,12,2};
  checkFaces(nearby);
  for(int minute:{30,37}){
    v.before={12,minute,59};v.after={12,minute+1,0};
    Plan four(v);
    assert(four.total==4 && four.count==2 && four.helpers[3]==2);
    if(minute==37){
      assert(four.crew[0].feet()-11>offY[scene::A]+1);
      assert(four.crew[1].feet()-four.crew[0].feet()>=17);
    }
    for(int i=0;i<four.total;++i)assert(four.moves[i].supply()==(minute==37));
  }
  v.before={19,59,59};v.after={20,0,0};assert(Plan(v).count==8);
  v.before={12,32,59};v.after={12,33,0};
  Plan p(v);
  assert(p.count==1 && p.total==1 && !p.moves[0].pass());
  assert(p.moves[0].src==scene::E && p.moves[0].dst==scene::C);
  v.before={12,38,59};v.after={12,39,0};assert(Plan(v).count==1);
  v.before={12,31,59};v.after={12,32,0};
  Plan two(v);assert(two.count==2 && two.helpers[3]==1);
  assert(two.moves[0].src==scene::C && !two.moves[0].pass());
  assert(two.moves[0].dst==(two.crew[1].leftIn?scene::E:scene::D));
  v.before={12,34,59};v.after={12,35,0};
  Plan five(v);assert(five.count==2 && five.total==2 && five.moves[0].toTop());
  assert(five.moves[1].supply() && five.moves[1].dst==scene::D);
  for(int n=0;n<10;++n)for(int day=1;day<=31;++day){
    View job=v;job.before={12,20+n,59,day,12,2};job.after={12,21+n,0,day,12,2};
    Plan p(job);
    int passes=0;
    for(int i=0;i<p.total;++i){
      auto& m=p.moves[i];
      if(m.pass()){
        assert(m.src==scene::G && m.dst==scene::E && m.digit==3);
        ++passes;
      }
      if(m.digit==3 && !m.spare() && n==6)
        assert(p.crew[m.giver].leftIn?m.slide():m.middleTurn());
    }
    assert(!p.bridges && passes==(n==9));
  }
  for(int digit:{3,6})for(bool lively:{false,true})for(bool dancers:{false,true}){
    View job=v;job.before.minute=20+digit;job.after.minute=21+digit;
    job.lively=lively;job.performers=dancers;
    Plan plan(job);
    assert(plan.count==2 && !plan.bridges && plan.helpers[3]==(digit==6));
    int discarded=0,direct=0,reused=0;
    for(int i=0;i<plan.total;i++){
      const auto& move=plan.moves[i];
      assert(!move.pass() && !move.supply());
      if(move.spare()){
        discarded|=1<<move.src;
        if(move.porter>=0)assert((move.src==scene::E || move.src==scene::D) && plan.crew[move.giver].level==1);
      }else{
        ++direct;
        assert(plan.crew[move.giver].level==0);
        assert(digit==3?move.topTurn():move.slide()||move.middleTurn());
        reused|=1<<move.src;
        job.phase=(move.start+move.stop)/2;
        Canvas c;c.draw(job);
        int cx=Plan::home(3);
        if(move.slide()){
          for(int y=offY[scene::B]-5;y<=offY[scene::B]+5;y++)assert(c.pixels[y*64+cx]==job.minute);
        }else{
          int pixels=0;
          for(int y=offY[scene::A];y<=offY[scene::B]+5;y++)for(int x=cx-4;x<=cx+4;++x)
            pixels+=c.pixels[y*64+x]==job.minute;
          assert(pixels>=3);
        }
      }
    }
    assert(direct==1 && !(discarded&reused));
    assert((discarded|reused)==(scene::masks[digit]&~scene::masks[digit+1]));
  }
  puts("Direct turns, slides and necessary handoffs for all ten transitions OK");
  v.before={20,59,59};v.after={21,0,0};
  v.minute=0;assert(Plan(v).count==2);
  v.hour=0;assert(Plan(v).count==0);
  puts("Full-size loads, two street helpers, two-way handoffs and surplus transfers between digits OK");
}
static void checkCarry(){
  // At 17:59 all four incoming pieces on the hour units fit on screen.
  // Compare to an installed bar, allowing gloves on the lower bevel.
  View v;v.before={17,59,59};v.after={18,0,0};v.phase=0;
  Plan p(v);
  Canvas frame,reference;
  reference.segment(8,8,false,v.hour);
  int visible=0;
  auto load=[&](Pose person,int t){
    v.phase=t;
    frame.draw(v);
    ++visible;
    assert(person.x>=5 && person.x<=58);
    for(int y=-1;y<=1;++y)for(int dx=-5+abs(y);dx<=5-abs(y);++dx){
      Ink actual=frame.pixels[(person.feet-11+y)*64+person.x+dx];
      if(y==1 && abs(dx)==3)assert(actual==0xfff2d3);
      else assert(actual==reference.pixels[(8+y)*64+8+dx]);
    }
  };
  for(int i=0;i<p.count;++i)
    if(p.crew[i].digit==1 && p.stock(i,0)){
      auto t=p.wait(p.crew[i]).since;
      assert(p.stock(i,t));
      load(p.pose(p.crew[i],t),t);
    }
  for(int i=0;i<p.total;++i){
    const auto& m=p.moves[i];
    if(m.digit==1 && m.porter>=0){
      int t=p.queue[1].footAt[0];
      assert(t<m.start && m.supply());
      load(p.porter(m,t),t);
    }
  }
  assert(visible==4);
}
static void checkBarSize(){
  for(int deg=-90;deg<=90;deg++){
    Canvas rotated;
    rotated.load(32,32,deg*(3.14159265f/180.f),frost);
    int area=0;
    for(Ink color:rotated.pixels)area+=bool(color);
    assert(area>=27 && area<=31);
    if(deg%90==0){
      Canvas fixed;fixed.segment(32,32,deg!=0,frost);
      assert(std::equal(fixed.pixels,fixed.pixels+4096,rotated.pixels));
      assert(area==29);
    }
  }
}
int main() {
  setenv("TZ","Europe/Berlin",1);tzset();
  checkCity();
  checkLevels();
  checkContrast();
  checkCarry();
  checkBarSize();
  checkTeams();
  checkTransparency();
  checkCalendar();
  Canvas f;
  for(int i=0;i<1440;++i) {
    int64_t change=stamp(12,26,23,0)+(i+1)*60;
    View v;realTime(v,change-12,500,true,local);
    assert(v.phase==0);checkFaces(v);
    // A transfer is worthwhile only where a digit has a net surplus
    // and another has a net deficit. A balanced swap adds no useful work.
    Plan routed(v);
    int surplus=0,deficit=0,incoming=0,outgoing=0;
    for(int d=0;d<4;++d){
      int delta=__builtin_popcount(routed.to.digits[d])-__builtin_popcount(routed.from.digits[d]);
      surplus+=std::max(0,-delta);deficit+=std::max(0,delta);
    }
    for(int k=0;k<routed.total;++k){
      incoming+=routed.moves[k].src<0;outgoing+=routed.moves[k].dst<0;
    }
    assert(bool(routed.bridges)==bool(surplus && deficit));
    assert(incoming==std::max(0,deficit-surplus) && outgoing==std::max(0,surplus-deficit));
    assert(v.before.minute==i%60 && v.before.hour==i/60);
    assert(v.after.minute==(i+1)%60 && v.after.hour==(i+1)/60%24);
    realTime(v,change,0,true,local);assert(v.phase==turn);checkFaces(v);
    assert(v.live.hour==v.after.hour && v.live.minute==v.after.minute);
    for(int age:{-8000,-6850,-4200,-3500,-1750,-558,-1,0,500,1300,2570,end-turn-1,end-turn}) {
      int64_t ms=change*1000+age;
      realTime(v,ms/1000,ms%1000,true,local);
      assert(v.phase==(age==end-turn?-1:turn+age));f.draw(v);
      Canvas curb;
      curb.pavement(v,v.horizon.sun.altitude);
      for(int k=64*(floorY+1);k<4096;++k)assert(f.pixels[k] && f.pixels[k]==curb.pixels[k]);
      assert((f.pixels[63*64+v.live.second+2]>>16)>=200);
      Canvas header;header.calendar(v.live,v.outsideTemp);
      assert(clearHeader(header,f));
    }
    realTime(v,change,0,false,local);
    assert(v.phase==-1);f.draw(v);
    auto face=scene::format(v.live.hour,v.live.minute);
    for(int d=0;d<4;++d) for(int j=0;j<7;++j) {
      int at=offY[j]*64+digitX[d]+offX[j];
      assert(bool(f.pixels[at])==bool(face.digits[d]&(1<<j)));
    }
  }
  for(int season:{0,1}) {
    time_t ts=season?stamp(10,25,1,0):stamp(3,29,1,0);
    for(int d:{-8,-1,0,3}){
      View v;realTime(v,ts+d,0,true,local);checkFaces(v);
      assert(v.before.hour==(season?2:1) && v.before.minute==59);
      assert(v.after.hour==(season?2:3) && v.after.minute==0);
    }
  }
  // When minutes are hidden the hourly crew has no exchange to make.
  // Give the two ladders separate exits even with both porters present.
  for(int day=1;day<=31;day++){
    View v;v.before={9,59,59,day,3,2};v.after={10,0,0,day,3,2};v.phase=0;v.minute=0;
    Plan p(v);
    assert(!p.bridges && p.count==4 && p.helpers[0]==2);
    for(int t=0;t<=end;t+=10)checkFrame(p,t);
  }
  for(int ms=0;ms<demoLength;ms+=50){
    View v;demo(v,ms);f.draw(v);
    assert(v.demo && v.live.hour==(ms<1600+turn?20:21));
  }
  View v;v.live=v.before=v.after={23,58,14,9,4,0};v.showSeconds=false;
  v.hour=0;v.minute=0x40ff33;f.draw(v);
  for(int y=digitTop;y<=cityTop;++y)for(int x=0;x<34;++x)assert(f.pixels[y*64+x]==0);
  assert(f.pixels[11*64+41]==v.minute);
  Canvas staticPaving;
  for(int second=0;second<60;++second){
    v.live.second=second;
    v.secondMs=second*16;
    staticPaving.draw(v);
    for(int k=64*(floorY+1);k<4096;++k)
      assert(f.pixels[k] && staticPaving.pixels[k]==f.pixels[k]);
  }
  v.hour=frost;v.before=v.live=v.after={18,58,14,9,4,0};f.draw(v);
  assert(f.pixels[10*64+22] && f.pixels[36*64+22]);
  assert(f.pixels[17*64+31] && f.pixels[29*64+31]);
  assert(!f.pixels[37*64+22] && !f.pixels[9*64+22]);
  printf("1440 minute boundaries, 18720 timed frames, %d preview frames, DST, static digits, colors and dimming OK\n",(demoLength+49)/50);
}
