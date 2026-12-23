#include "doublejump.h"
#include "pad.h"

static int IsLateJump(const double_jump *jump, int32_t velocity_y) {
  return JumpGraceCountsAsFloor(&jump->late_jump, velocity_y, PAD_CROSS);
}

/* a jump always leaves him rising the next frame; a state that doesn't jump ignores the tap */
static void GiveBackAnIgnoredAirJump(double_jump *jump, int32_t velocity_y) {
  if (jump->air_jump_tried && velocity_y <= 0)
    jump->air_jump_used = 0;
  jump->air_jump_tried = 0;
}

int DoubleJumpTakeAirJump(double_jump *jump, int on_floor, int32_t velocity_y, int jump_tapped,
  int landing_soon) {
  JumpGraceTrackFloor(&jump->late_jump, on_floor);
  if (on_floor) {
    jump->air_jump_used = 0;
    return 0;
  }
  GiveBackAnIgnoredAirJump(jump, velocity_y);
  if (!jump_tapped || jump->air_jump_used || landing_soon) { return 0; }
  if (IsLateJump(jump, velocity_y)) { return 0; }
  jump->air_jump_used = 1;
  jump->air_jump_tried = 1;
  return 1;
}
