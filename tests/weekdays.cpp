#include "Crew64.hpp"
#include <array>
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace {
using crew::Canvas;
using crew::Clock;
using crew::Ink;

// Independent reference by character, unrelated to the renderer's font indices.
// Each five-bit row runs from the left edge (bit 4) to the right (bit 0).
using Glyph = std::array<unsigned char, 7>;
Glyph glyph(char c) {
  switch (c) {
    case 'A': return {0b01110,0b10001,0b10001,0b11111,0b10001,0b10001,0b10001};
    case 'D': return {0b11110,0b10001,0b10001,0b10001,0b10001,0b10001,0b11110};
    case 'E': return {0b11111,0b10000,0b10000,0b11110,0b10000,0b10000,0b11111};
    case 'F': return {0b11111,0b10000,0b10000,0b11110,0b10000,0b10000,0b10000};
    case 'H': return {0b10001,0b10001,0b10001,0b11111,0b10001,0b10001,0b10001};
    case 'I': return {0b01110,0b00100,0b00100,0b00100,0b00100,0b00100,0b01110};
    case 'M': return {0b10001,0b11011,0b10101,0b10101,0b10001,0b10001,0b10001};
    case 'N': return {0b10001,0b11001,0b11001,0b10101,0b10011,0b10011,0b10001};
    case 'O':
    case '0': return {0b01110,0b10001,0b10001,0b10001,0b10001,0b10001,0b01110};
    case 'R': return {0b11110,0b10001,0b10001,0b11110,0b10100,0b10010,0b10001};
    case 'S': return {0b01111,0b10000,0b10000,0b01110,0b00001,0b00001,0b11110};
    case 'T': return {0b11111,0b00100,0b00100,0b00100,0b00100,0b00100,0b00100};
    case 'U': return {0b10001,0b10001,0b10001,0b10001,0b10001,0b10001,0b01110};
    case 'W': return {0b10001,0b10001,0b10001,0b10101,0b10101,0b10101,0b01010};
    case '1': return {0b00100,0b01100,0b00100,0b00100,0b00100,0b00100,0b01110};
    case '2': return {0b01110,0b10001,0b00001,0b00010,0b00100,0b01000,0b11111};
    case '3': return {0b11110,0b00001,0b00001,0b01110,0b00001,0b00001,0b11110};
    case '4': return {0b00010,0b00110,0b01010,0b10010,0b11111,0b00010,0b00010};
    case '5': return {0b11111,0b10000,0b10000,0b11110,0b00001,0b00001,0b11110};
    case '6': return {0b01110,0b10000,0b10000,0b11110,0b10001,0b10001,0b01110};
    case '7': return {0b11111,0b00001,0b00010,0b00100,0b01000,0b01000,0b01000};
    case '8': return {0b01110,0b10001,0b10001,0b01110,0b10001,0b10001,0b01110};
    case '9': return {0b01110,0b10001,0b10001,0b01111,0b00001,0b00001,0b01110};
    default: std::abort();
  }
}

void check(Clock date, const char* text) {
  constexpr Ink day = 0x64b3cb, number = 0xa9dbea, demo = 0xffad43;
  Canvas image;
  std::array<Ink, 64*64> expected{};
  // Detect erased pixels too, including spaces and the gap below the header.
  const int top = std::strcmp(text, "DEMO") == 0 ? 3 : 0;
  for (int i = 0; i < 64*64; ++i) image.pixels[i] = expected[i] = 0x330000u + i;
  auto place = [&](char ch, int x, Ink color) {
    const Glyph rows = glyph(ch);
    for (int row = 0; row < 7; ++row)
      for (int col = 0; col < 5; ++col)
        if ((rows[row] >> (4-col)) & 1) expected[64*(top+row)+x+col] = color;
  };
  if (std::strcmp(text, "DEMO") == 0) {
    // DEMO occupies x=20..42, leaving margins of 20 and 21 pixels.
    place('D',20,demo); place('E',26,demo); place('M',32,demo); place('O',38,demo);
  } else {
    place(text[0],18,day); place(text[1],24,day); place(text[2],30,day);
    place(text[4],37,number); place(text[5],43,number);
    for (int y : {5,6}) expected[y*64+49] = expected[y*64+50] = day;
    place(text[7],52,number); place(text[8],58,number);
    // The widest layout still has two margins and a full gap before the day.
    constexpr const char* cold[]={
      ".....##....#..###",
      "....#..#..##..#.#",
      ".......#...#..###",
      ".##...#....#.....",
      ".....#.....#.....",
      "....#......#.....",
      "....####..###...."
    };
    for(int y=0;y<7;++y)for(int x=0;x<17;++x)
      if(cold[y][x]=='#')expected[64*y+x]=0x7adfff;
  }
  image.calendar(date,-20.5f);
  for (int i = 0; i < 64*64; ++i) {
    if (image.pixels[i] != expected[i]) {
      std::fprintf(stderr, "%s (d=%d m=%d dow=%d) at (%d,%d): expected %06x, got %06x\n",
                   text, date.day, date.month, date.dow, i%64, i/64,
                   unsigned(expected[i]), unsigned(image.pixels[i]));
      std::abort();
    }
  }
}
void checkTemperature(){
  crew::View face;
  auto render=[&](float t,float phase){
    Canvas image;
    face.outsideTemp=t;
    face.moon=phase;
    image.draw(face);
    return image;
  };
  auto same=[](const Canvas& a,const Canvas& b){
    return !std::memcmp(a.pixels,b.pixels,sizeof(a.pixels));
  };
  const auto missing=render(NAN,.5f);
  for(float t:{-91.f,91.f,-INFINITY,INFINITY})assert(same(missing,render(t,.25f)));
  assert(missing.pixels[3*64+3] && missing.pixels[3*64+7]);
  assert(!missing.pixels[3*64+6] && !missing.pixels[1*64+12]);
  assert(same(render(-.49f,.5f),render(0.f,-1.f)));
  assert(same(render(9.5f,0),render(10.f,.75f)));
  assert(!same(render(0.f,.5f),missing));
  for(int n=-90;n<=90;++n){
    const auto image=render(float(n),0);
    assert(!same(image,missing));
    if(n>-90)assert(!same(image,render(float(n-1),0)));
    for(int y=0;y<64;++y)for(int x=0;x<64;++x)
      if(y>6||x<1||x>16)
        assert(image.pixels[y*64+x]==missing.pixels[y*64+x]);
  }
}
}  // namespace

int main() {
  // The actual week from 27 December 2026 through 2 January 2027.
  check({23,59,59,27,12,0}, "SUN 27.12");
  check({0,0,0,28,12,1},    "MON 28.12");
  check({0,0,0,29,12,2},    "TUE 29.12");
  check({0,0,0,30,12,3},    "WED 30.12");
  check({0,0,0,31,12,4},    "THU 31.12");
  check({0,0,0,1,1,5},      "FRI 01.01");
  check({0,0,0,2,1,6},      "SAT 02.01");
  check({12,34,56,4,5,1},   "MON 04.05");
  check({12,34,56,5,6,5},   "FRI 05.06");
  for (const Clock invalid : {Clock{0,0,0,0,1,0}, Clock{0,0,0,32,1,0},
                              Clock{0,0,0,1,0,0}, Clock{0,0,0,1,13,0},
                              Clock{0,0,0,1,1,-1}, Clock{0,0,0,1,1,7}})
    check(invalid, "DEMO");
  checkTemperature();
  std::puts("Temperature, SUN..SAT, DD.MM, centered DEMO and all untouched pixels verified");
}
