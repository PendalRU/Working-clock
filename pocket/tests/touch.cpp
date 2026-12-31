#include "../include/Touch.hpp"
#include <cassert>
#include <cstdio>

using pixel::Touch;

static bool tap(Touch &t, uint32_t start, uint32_t length = 80, uint16_t x = 2200) {
  assert(!t.sample(start, 500, x, 1800));
  assert(!t.sample(start+10, 500, x, 1800));
  assert(t.down);
  assert(!t.sample(start+length, 0, 0, 0));
  assert(!t.sample(start+length+12, 0, 0, 0));
  assert(t.down);
  return t.sample(start+length+24, 0, 0, 0);
}

int main() {
  Touch a;
  assert(!tap(a, 100));
  assert(tap(a, 290, 100, 2420));
  assert(!tap(a, 510));  // A triple tap fires once.
  assert(!a.down && a.taps == 3 && a.doubles == 1);
  assert(!tap(a, 1500));
  assert(!tap(a, 2101)); // Gap is too long.
  assert(tap(a, 2701));  // 520 ms after release.
  assert(a.doubles == 2);

  Touch b;
  assert(!tap(b, 5));
  assert(!tap(b, 200, 420));  // Hold cancels the pair.
  assert(!tap(b, 700));
  assert(!tap(b, 900, 80, 3400)); // Far away.
  assert(tap(b, 1070, 40, 3500));
  assert(b.doubles == 1);

  Touch c;
  assert(!tap(c, 10));
  for (uint32_t t=160; t<210; t+=10)
    assert(!c.sample(t, 800, t==180 ? 3000 : 2100, 1800));
  assert(!c.sample(210, 0, 0, 0));
  assert(!c.sample(235, 0, 0, 0));  // Drag returned to origin.
  assert(!tap(c, 300));
  assert(!tap(c, 410));  // 30 ms contact bounce.
  assert(c.taps == 2 && !c.doubles);

  Touch d;
  assert(!d.sample(0, 600, 2200, 1800));
  assert(!d.sample(5, 0, 0, 0));
  assert(!d.down && !d.taps);
  assert(!d.sample(10, 480, 2200, 1800));
  assert(!d.sample(20, 480, 2200, 1800));
  assert(!d.sample(40, 0, 0, 0));
  assert(!d.sample(60, 170, 0, 0));  // Brief pressure loss.
  assert(d.down);
  assert(!d.sample(90, 0, 0, 0));
  assert(!d.sample(120, 0, 0, 0));
  assert(tap(d, 185));
  assert(d.taps == 2 && d.doubles == 1);

  Touch e;
  assert(!tap(e, UINT32_MAX-40));
  assert(tap(e, 180));
  assert(e.doubles == 1);
  puts("Double tap, bounce, hold, drag, separation and rollover passed.");
}
