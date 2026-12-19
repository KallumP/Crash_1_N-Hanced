#include "doublejump.h"

static int IsLateJump(const double_jump *jump, int32_t velocity_y) {
  return JumpGraceCountsAsFloor(&jump->late_jump, velocity_y, CRASH_JUMP_BUTTON);
}

int DoubleJumpTakeAirJump(double_jump *jump, int on_floor, int32_t velocity_y, int jump_tapped) {
  JumpGraceTrackFloor(&jump->late_jump, on_floor);
  if (on_floor) {
    jump->air_jump_used = 0;
    return 0;
  }
  if (!jump_tapped || jump->air_jump_used || IsLateJump(jump, velocity_y)) { return 0; }
  jump->air_jump_used = 1;
  return 1;
}
