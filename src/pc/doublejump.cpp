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

/* the game moves him velocity * ticks / 1024 a frame */
static int32_t FallInAFrame(int32_t velocity_y, int32_t frame_ticks) {
  return (int32_t)(-(int64_t)velocity_y * frame_ticks / 1024);
}

int32_t DoubleJumpLandingReach(int32_t velocity_y, int32_t frame_ticks) {
  int32_t reach;

  if (velocity_y >= 0) { return 0; }
  reach = FallInAFrame(velocity_y, frame_ticks) * DOUBLE_JUMP_LANDING_FRAMES;
  return max(reach, DOUBLE_JUMP_LEAST_REACH);
}

static int OverlapAcrossTheFloor(const bound *a, const bound *b) {
  return a->p1.x < b->p2.x && b->p1.x < a->p2.x
    && a->p1.z < b->p2.z && b->p1.z < a->p2.z;
}

int DoubleJumpBoxIsUnderFeet(const bound *player, const bound *box, int32_t reach) {
  int32_t feet = player->p1.y;
  int32_t box_top = box->p2.y;

  if (!OverlapAcrossTheFloor(player, box)) { return 0; }
  return box_top <= feet && box_top >= feet - reach;
}
