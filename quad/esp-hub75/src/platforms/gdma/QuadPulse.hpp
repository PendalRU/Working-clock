#pragma once

// ESP32-S3, 256 columns, 32 row pairs, 7 bitplanes, transition 3.
// The data latched at the END of each transfer is visible during the next.
// Transfer indices: 0 1 2 3 4 5 5 6 6 6 6
// Visible planes:   6 0 1 2 3 4 5 5 6 6 6   (first 6 from previous row)
namespace quad {
constexpr int pulseTicks(int transfer, int step) {
  constexpr int length[] = {16,1,2,4,8,16,16};
  return transfer < 0 || transfer > 6 || step <= 0 ? 0
      : length[transfer] * (step < 15 ? step : 15);
}
}
