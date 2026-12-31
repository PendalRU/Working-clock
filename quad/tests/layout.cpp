#include "QuadLayout.hpp"

#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace {
constexpr int size = 128, tile = 64, width = 256;
using Frame = std::array<uint32_t, size * size>;

// Independent wiring diagrams read from the LED side. Within each diagram the
// cells are TL, TR / BL, BR and the numbers start at the controller's plug.
constexpr int cable[4][2][4] = {
    {{1,2,4,3}, {1,4,2,3}},  // start TL, clockwise and counterclockwise
    {{4,1,3,2}, {2,1,3,4}},  // start TR
    {{3,4,2,1}, {3,2,4,1}},  // start BR
    {{2,3,1,4}, {4,3,1,2}},  // start BL
};
constexpr int offset[] = {192,128,64,0};  // last bits shifted stay at panel 1

[[noreturn]] void fail(const quad::Layout &q, const char *why, int x, int y) {
  std::fprintf(stderr,
      "%s at (%d,%d), first=%d ccw=%d turns=%d%d%d%d whole=%d\n",
      why,x,y,q.first,q.counterclockwise,q.turn[0],q.turn[1],q.turn[2],q.turn[3],q.whole);
  std::exit(1);
}

void rotate(int &x, int &y, int side, int count) {
  while (count-- > 0) {
    const int old_x = x;
    x = side - 1 - y;
    y = old_x;
  }
}

// Push each original pixel out to the chain, independently of the driver's
// inverse sampling, scanline increments, quadrant helpers and test renderer.
int destination(const quad::Layout &q, int x, int y, bool calibration) {
  if (!calibration) rotate(x,y,size,q.whole);
  const int cell = (y/tile)*2 + x/tile;
  const int panel = cable[q.first][q.counterclockwise][cell] - 1;
  x %= tile;
  y %= tile;
  rotate(x,y,tile,q.turn[panel]);
  return y*width + offset[panel] + x;
}

uint32_t pixel(int x, int y) {
  return uint32_t(x << 16 | y << 8 | ((x*37 + y*13) & 255));
}

// Correct once per pixel. Distinct channels make RGB/BGR swaps visible.
uint32_t correct(uint32_t rgb) { return rgb ^ 0x5297cb; }

// Expected calibration artwork in fixed physical coordinates. The center
// spans all four panels, and each cable number must travel with its panel.
Frame chart(const quad::Layout &q) {
  Frame image{};
  constexpr const char *digits[] = {
    ".#." "##." ".#." ".#." "###",
    "###" "..#" "###" "#.." "###",
    "###" "..#" "###" "..#" "###",
    "#.#" "#.#" "###" "..#" "..#"
  };
  constexpr const char *letters[] = {
    "###" ".#." ".#." ".#." ".#.",
    "##." "#.#" "##." "#.#" "##.",
    "#.." "#.." "#.." "#.." "###",
    "##." "#.#" "##." "#.#" "#.#"
  };
  constexpr uint32_t ink[] = {0x43d9ff,0xff9637,0xbb84ff,0x42eb9f};
  for (int cell=0; cell<4; ++cell) {
    const int n = cable[q.first][q.counterclockwise][cell]-1;
    auto dot = [&](int x, int y, uint32_t rgb) {
      image[(cell/2*tile + y)*size + cell%2*tile + x] = rgb;
    };
    for (int i=0; i<tile; ++i) {
      dot(0,i,0x37536e); dot(63,i,0x37536e);
      dot(i,0,0x37536e); dot(i,63,0x37536e);
    }
    constexpr int half_width[] = {2,2,3,4,5,6,7,8,2,2,2,2,2};
    for (int i=0; i<13; ++i)
      for (int j=-half_width[i]; j<half_width[i]; ++j) dot(32+j,6+i,0xe9f8ff);
    auto glyph = [&](int x, int y, int scale, const char *mask, uint32_t rgb) {
      for (int i=0; i<15; ++i) if (mask[i]=='#')
        for (int j=0; j<scale; ++j) for (int k=0; k<scale; ++k)
          dot(x+(i%3)*scale+j,y+(i/3)*scale+k,rgb);
    };
    glyph(26,23,4,digits[n],ink[n]);
    glyph(25,48,2,letters[cell/2],0xc3e6ff);
    glyph(33,48,2,letters[2+cell%2],0xc3e6ff);
  }
  for (int y=53; y<=74; ++y) for (int x=53; x<=74; ++x) {
    const double r2 = (x-63.5)*(x-63.5) + (y-63.5)*(y-63.5);
    if (r2<=9 || (r2>=8.5*8.5 && r2<=10.5*10.5)) image[y*size+x]=0xffc258;
  }
  return image;
}

void check(const quad::Layout &q, const Frame &art, bool calibration) {
  Frame expected;
  expected.fill(0xffffffffu);
  for (int y=0; y<size; ++y) for (int x=0; x<size; ++x) {
    const int dst = destination(q,x,y,calibration);
    if (dst<0 || dst>=size*size || expected[dst]!=0xffffffffu)
      fail(q,"Forward mapping collision",x,y);
    expected[dst] = correct(calibration ? art[y*size+x] : pixel(x,y));
  }

  std::array<bool,size*size> sampled{};
  std::array<bool,4*tile> written{};
  int samples=0, strips=0, corrections=0;
  q.paint(calibration,
    [&](int x, int y) {
      if (calibration || x<0 || x>=size || y<0 || y>=size || sampled[y*size+x])
        fail(q,"Unexpected, invalid or duplicate source",x,y);
      sampled[y*size+x]=true;
      ++samples;
      return pixel(x,y);
    },
    [&](uint32_t c,int,int) { ++corrections; return correct(c); },
    [&](int x, int y, const uint8_t *bgr) {
      if (x<0 || x>=width || x%tile || y<0 || y>=tile || written[y*4 + x/tile])
        fail(q,"Invalid or duplicate strip",x,y);
      written[y*4 + x/tile]=true;
      ++strips;
      for (int i=0; i<tile; ++i) {
        const uint32_t actual = bgr[3*i+2]*65536u + bgr[3*i+1]*256u + bgr[3*i];
        if (actual!=expected[y*width+x+i])
          fail(q,calibration ? "Calibration BGR mismatch" : "Scene BGR mismatch",x+i,y);
      }
    });
  if (samples!=(calibration ? 0 : size*size) || strips!=4*tile || corrections!=size*size)
    fail(q,"Incomplete frame",samples,strips);
}
} // namespace

int main() {
  quad::Layout q;
  int tested=0;
  for (q.first=0; q.first<4; ++q.first) for (bool ccw : {false,true}) {
    q.counterclockwise=ccw;
    const auto art=chart(q);
    for (int turns=0; turns<256; ++turns) {
      for (int i=0; i<4; ++i) q.turn[i]=(turns >> (2*i)) & 3;
      for (q.whole=0; q.whole<4; ++q.whole) {
        check(q,art,false);
        check(q,art,true);
        ++tested;
      }
    }
  }
  std::printf("PASS: %d layouts, %d scene + calibration pixels\n",tested,tested*2*size*size);
}
