#pragma once
#include "Notices.hpp"

namespace crew {
// Sample the edition-specific inputs immediately before drawing. The alarm
// latches the selected output when it starts, including across snoozes.
struct SceneInput {
  bool online=false, dance=false;
  float speed=0, cover=0, bearing=0;
  Notice alert=None;
  unsigned alarmTarget=0;
};
inline SceneInput inputs;
} // namespace crew
