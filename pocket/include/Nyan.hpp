#pragma once
#include "Panel.hpp"

namespace pixel::nyan {
// The supplied 400 px picture has a 70-cell grid. Pose zero uses the
// original 32 by 20 cells. Only dots are transparent, including by the feet.
inline constexpr int duration=10000;
inline constexpr bool selected(uint32_t key){return (key&255u)==16u;}
inline constexpr uint32_t ribbon[]={0xff0000,0xff9900,0xffff00,0x33ff00,0x0099ff,0x6633ff};
inline constexpr int column(int age){return age/40-32;}
inline constexpr int skyLine(int x){
  // A shallow arc between the towers. The wake follows the same path.
  int dx=std::clamp(x-80,-96,96);
  return 52+(16*dx*dx+4608)/9216;
}

inline void sprite(Panel &p,int left,int top,int beat,bool reverse){
  static constexpr char toast[][22]={
    "..#################..",
    ".#bbbbbbbbbbbbbbbbb#.",
    "#bbbpppppppppppppbbb#",
    "#bbppppppsppspppppbb#",
    "#bppsppppppppppppppb#",
    "#bppppppppppppppsppb#",
    "#bpppppppppppppppppb#",
    "#bppppppsppppppppppb#",
    "#bpppppppppppppspppb#",
    "#bpppspppppppppppppb#",
    "#bpppppppspppppppppb#",
    "#bpsppppppppppsppppb#",
    "#bpppppppppppppppppb#",
    "#bpppppspppppppppppb#",
    "#bbpspppppppppppppbb#",
    "#bbbpppppppppppppbbb#",
    ".#bbbbbbbbbbbbbbbbb#.",
    "..#################.."};
  static constexpr char head[][17]={
    "..##........##..",
    ".#gg#......#gg#.",
    ".#ggg#....#ggg#.",
    ".#gggg####gggg#.",
    ".#gggggggggggg#.",
    "#gggggggggggggg#",
    "#gggw#gggggw#gg#",
    "#ggg##ggg#g##gg#",
    "#gccgggggggggcc#",
    "#gccg#gg#gg#gcc#",
    ".#ggg#######gg#.",
    "..#gggggggggg#..",
    "...##########..."};
  static constexpr char tails[][7][8]={
    {"####...","#gg##..","##gg###",".##gg##","..##gg#","...####",".....##"},
    {".......",".......","###....","#g#####","#ggggg#",".######","......."},
    {".......",".......","....###","..###g#","###ggg#","#gg####","###...."}};
  // The paws scissor in pairs. A small delay in the head motion keeps
  // the gaze steady as the pastry rises and falls.
  struct Step {int8_t tail,hx,hy,rear,front,up;};
  static constexpr Step poses[]={{0,0,0,0,0,0},{1,0,0,1,-1,0},{2,-1,-1,2,-1,1},
                          {2,-1,-1,2,0,1},{1,0,0,1,1,0},{0,0,1,0,1,0}};
  const Step s=poses[beat%6];
  auto row=[&](int x,int y,const char* data){
    for(;*data;++data,++x){
      uint32_t c=0;
      switch(*data){
        case '.':continue;
        case 'g':c=0x999999;break;
        case 'p':c=0xff99ff;break;
        case 's':c=0xff3399;break;
        case 'b':c=0xffcc99;break;
        case 'c':c=0xff9999;break;
        case 'w':c=0xffffff;break;
      }
      p.dot(reverse?159-left-x:left+x,top+y,c);
    }
  };
  for(int j=0;j<7;j++)row(0,j+7,tails[s.tail][j]);
  row(5+s.rear,16,"###");
  row(4+s.rear,17,"#ggg#");
  row(4+s.rear,18,"#gg##");
  row(4+s.rear,19,"####");
  for(int foot:{10-s.rear/2,19+s.front,24-s.front}){
    int up=foot<15?s.up:foot<23?0:s.up;
    row(foot,17-up,"#gg#");
    row(foot,18-up,"#gg#");
    row(foot,19-up,foot<15?"###":foot<23?".###":".##");
  }
  for(int j=0;j<18;j++)row(6,j,toast[j]);
  for(int j=0;j<13;j++)row(16+s.hx,j+5+s.hy,head[j]);
}
inline void paint(Panel &p,int age,bool reverse){
  if(age<0||age>=duration)return;
  const int left=column(age),beat=age/100%6;
  if(left>=160||left+32<=0)return;
  sprite(p,left,skyLine(left+16)+(beat<3?0:1),beat,reverse);
}

// Draw before the dial so the rainbows never erase the segments.
inline void trail(Panel &p,int age,bool reverse){
  if(age<0||age>=duration)return;
  const int at=column(age)+7;
  const float fade=std::min(1.f,(duration-age)/1000.f);
  for(int d=0;d<84;d++){
    const int u=at-d;
    if(u<0)break;
    if(u>=160)continue;
    int x=reverse?159-u:u;
    const float alpha=fade*(.88f*std::min(1.f,(84-d)/51.f));
    const int top=skyLine(u+9)+1+(((d+age/50)/8)&1);
    for(int band=0;band<6;band++)
      for(int y=0;y<3;y++)p.tint(x,top+3*band+y,ribbon[band],alpha);
  }
}
inline void pass(Panel &p,int age,bool reverse){
  trail(p,age,reverse);
  paint(p,age,reverse);
}
} // namespace pixel::nyan
