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

int DoubleJumpTakeAirJump(double_jump *jump, int on_floor, int32_t velocity_y, int jump_tapped) {
  JumpGraceTrackFloor(&jump->late_jump, on_floor);
  if (on_floor) {
    jump->air_jump_used = 0;
    return 0;
  }
  GiveBackAnIgnoredAirJump(jump, velocity_y);
  if (!jump_tapped || jump->air_jump_used || IsLateJump(jump, velocity_y)) { return 0; }
  jump->air_jump_used = 1;
  jump->air_jump_tried = 1;
  return 1;
}

/* the game's own step: it moves him velocity * ticks / 1024, then takes gravity off his velocity */
static int64_t RiseInAFrame(int32_t velocity_y) {
  return (int64_t)velocity_y * DOUBLE_JUMP_FRAME_TICKS / 1024;
}

static int32_t VelocityAFrameOn(int32_t velocity_y) {
  int64_t slowed = (int64_t)velocity_y - DOUBLE_JUMP_GRAVITY * DOUBLE_JUMP_FRAME_TICKS;

  if (slowed < DOUBLE_JUMP_FASTEST_FALL) { return DOUBLE_JUMP_FASTEST_FALL; }
  return (int32_t)slowed;
}

int32_t DoubleJumpLandingReach(int32_t velocity_y) {
  int64_t risen = 0;
  int frame;

  for (frame = 0; frame < DOUBLE_JUMP_LANDING_FRAMES; frame++) {
    risen += RiseInAFrame(velocity_y);
    velocity_y = VelocityAFrameOn(velocity_y);
  }
  if (risen >= 0) { return 0; }
  return (int32_t)-risen;
}

/* the edges the game's own TestBoundIntersection counts: one touching from lower x or z, not from higher */
static int OverlapAcrossTheFloor(const bound *footprint, const bound *box) {
  return box->p1.x < footprint->p2.x && box->p2.x >= footprint->p1.x
    && box->p1.z < footprint->p2.z && box->p2.z >= footprint->p1.z;
}

int DoubleJumpBoxIsUnderFeet(const bound *footprint, const bound *box, int32_t reach) {
  int32_t feet = footprint->p1.y;
  int32_t box_top = box->p2.y;

  if (!OverlapAcrossTheFloor(footprint, box)) { return 0; }
  return box_top <= feet + DOUBLE_JUMP_LANDING_STEP_UP && box_top >= feet - reach;
}

/* tnt, basic, arrow, checkpoint, slatted, life, aku aku, question and iron arrow: he stands on the rest */
static const int bouncy_box_subtypes[] = { 0, 2, 3, 4, 6, 8, 9, 10, 15 };

static int IsABouncyBoxSubtype(int subtype) {
  for (int bouncy : bouncy_box_subtypes) {
    if (subtype == bouncy) { return 1; }
  }
  return 0;
}

int DoubleJumpBoxBouncesHim(int gool_type, int subtype) {
  return gool_type == GOOL_BOX_TYPE && IsABouncyBoxSubtype(subtype);
}
