#include "doublejump.h"

/* whether crash, tapping jump this frame, counts as on the floor to jump again in the air */
int DoubleJumpCountsAsFloor(double_jump *jump, int on_floor, int jump_tapped) {
  if (on_floor) {
    jump->air_jump_used = 0;
    return 0;
  }
  if (!jump_tapped || jump->air_jump_used) { return 0; }
  jump->air_jump_used = 1;
  return 1;
}
