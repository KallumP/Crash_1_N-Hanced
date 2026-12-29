#include "shadow_depth.h"

int32_t ShadowDepth(int32_t z, int32_t camera_height) {
  if (camera_height <= SHADOW_FLOOR_OVER_IT) { return z; }
  return static_cast<int64_t>(z) * (camera_height - SHADOW_FLOOR_OVER_IT) / camera_height;
}

int ShadowIsSunk(const char *code, int in_custom_level) {
  return 0;
}
