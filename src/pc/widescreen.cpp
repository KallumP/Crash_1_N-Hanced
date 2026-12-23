#include "widescreen.h"
#include "playablelevel.h"
#include "screen_fit.h"

int WidescreenApplies(int setting_on, int lid) {
  return setting_on && IsPlayableLevel(lid);
}

int32_t WidescreenKeepOffScreen(int32_t x) {
  if (x == SCREEN_PLANE_BLINK_OFF_X) { return SCREEN_PLANE_WIDE_HIDDEN_X; }
  return x;
}

int WidescreenKeepsHudOffScreen(int wide_level, uint32_t status_b) {
  return wide_level && GoolIsOnScreenPlane(status_b);
}

int32_t WidescreenStretchX(int32_t x, int picture_columns) {
  return (int32_t)(((int64_t)x * picture_columns) / PICTURE_COLUMNS);
}

int WidescreenStretchesOnScreen(int wide_level, uint32_t exec_eid, uint32_t status_b) {
  return wide_level && exec_eid == BRIDGE_EXEC_EID && GoolIsOnScreenPlane(status_b);
}
