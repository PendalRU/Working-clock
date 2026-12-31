#pragma once
#include <esp_heap_caps.h>
#include <new>
#include "Crew64.hpp"
#include "Panel.hpp"

namespace quad {
// Long-lived workspaces. HUB75 DMA needs contiguous on-chip memory, so
// the art buffers belong in PSRAM, never on the ESPHome loop stack.
template<class T> T *workspace(bool fallback=false) {
  void *p=heap_caps_malloc(sizeof(T),MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  if(!p && fallback)p=heap_caps_malloc(sizeof(T),MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
  return p ? new(p) T{} : nullptr;
}
} // namespace quad
