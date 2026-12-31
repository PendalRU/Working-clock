#pragma once
#include "Notices.hpp"
#include <string>
#include <cmath>

namespace crew {
// Sample the edition-specific inputs immediately before drawing. The alarm
// latches the selected output when it starts, including across snoozes.
struct SceneInput {
  bool online=false, dance=false;
  float speed=0, cover=0, bearing=0;
  bool airTraffic=false, serviceVan=false, downloadTruck=false;
  float lat=NAN, lon=NAN, temperature=NAN, ppmLimit=NAN;
  std::string conditions;
  Notice alert=None;
  unsigned alarmTarget=0;
};
inline SceneInput inputs;
} // namespace crew
