#include "slide.h"
#include "pad.h"
#include "spin.h"

#define PAD_DIRECTIONS (PAD_UP | PAD_RIGHT | PAD_DOWN | PAD_LEFT)
#define PAD_SLIDE      (PAD_R1 | PAD_CIRCLE)

static int CanSlideFrom(uint32_t state) {
  return state == CRASH_RUN_STATE || state == CRASH_STAND_STATE || state == CRASH_GROUND_SPIN_END_STATE;
}

static int IsInGroundSpin(uint32_t state) {
  return state == CRASH_SPIN_CHARGE_STATE || state == CRASH_GROUND_SPIN_STATE || state == CRASH_GROUND_SPIN_END_STATE;
}

static void SeeFloor(crash_slide *slide, const slide_player *player) {
  slide->frames_off_floor = player->on_floor ? 0 : slide->frames_off_floor + 1;
}

static int IsNearFloor(const crash_slide *slide) {
  return slide->frames_off_floor <= SLIDE_FLOOR_GRACE;
}

/* kept through a slide or a ground spin, and otherwise only good for the frame it's made */
static void SeeTap(crash_slide *slide, const slide_player *player) {
  if (player->tapped & PAD_SLIDE)
    slide->tap_frames_left = SLIDE_TAP_FRAMES + 1; /* this frame, and those after it */
  else if (!IsInGroundSpin(player->state))
    slide->tap_frames_left = 0;
  else if (slide->tap_frames_left > 0)
    slide->tap_frames_left--;
}

static int IsAskedFor(const crash_slide *slide, const slide_player *player) {
  return slide->tap_frames_left > 0 && IsNearFloor(slide) && (player->held & PAD_DIRECTIONS);
}

static int IsSpinAskedFor(const slide_player *player) {
  if (player->tapped & PAD_SQUARE) { return 1; }
  return (player->tapped & PAD_CIRCLE) && !(player->held & PAD_DIRECTIONS);
}

static slide_step Begin(crash_slide *slide) {
  slide->phase = SLIDE_ON;
  slide->tap_frames_left = 0;
  slide->frames = 0;
  return SLIDE_BEGINS;
}

static slide_step StepWhileOn(const crash_slide *slide, const slide_player *player) {
  if ((player->tapped & PAD_CROSS) && player->on_floor) { return SLIDE_JUMPS; }
  if (IsSpinAskedFor(player) && player->spins_left > 0) { return SLIDE_SPINS; }
  if (slide->frames < SLIDE_FRAMES) { return SLIDE_CARRIES_ON; }
  if (IsAskedFor(slide, player)) { return SLIDE_BEGINS; }
  return IsNearFloor(slide) ? SLIDE_ENDS_RUNNING : SLIDE_ENDS_FALLING;
}

static int IsInAnySpin(uint32_t state) {
  return IsInGroundSpin(state) || state == CRASH_AIR_SPIN_STATE || state == CRASH_AIR_SPIN_END_STATE;
}

static void AskForSpin(crash_slide *slide, const slide_player *player) {
  slide->tap_frames_left = 0;
  slide->phase = SLIDE_SPIN_ASKED;
  slide->spin_started = player->spin_started;
}

int SlideIsSpin(const crash_slide *slide) {
  return slide->phase == SLIDE_SPIN_ASKED || slide->phase == SLIDE_SPIN_ON;
}

/* it's over once he's out of it, or in another spin */
static void SeeSpin(crash_slide *slide, const slide_player *player) {
  int has_another_started = player->spin_started != slide->spin_started;

  if (!SlideIsSpin(slide)) { return; }
  slide->spin_started = player->spin_started;
  if (!IsInAnySpin(player->state))
    slide->phase = SLIDE_OFF;
  else if (has_another_started)
    slide->phase = slide->phase == SLIDE_SPIN_ASKED ? SLIDE_SPIN_ON : SLIDE_OFF;
}

static int IsInAirSpin(uint32_t state) {
  return state == CRASH_AIR_SPIN_CHARGE_STATE || state == CRASH_AIR_SPIN_STATE || state == CRASH_AIR_SPIN_END_STATE;
}

static int IsInAJump(uint32_t state) {
  return state == CRASH_JUMP_STATE || state == CRASH_JUMP_FALL_STATE || state == CRASH_FALL_STATE || IsInAirSpin(state);
}

/* a jump tapped in the air is another jump */
static int HasJumpEnded(const slide_player *player) {
  return !player->is_rising || (player->tapped & PAD_CROSS) || !IsInAJump(player->state);
}

static void SeeJump(crash_slide *slide, const slide_player *player) {
  if (HasJumpEnded(player))
    slide->jump = SLIDE_JUMP_OFF;
  else if (slide->jump == SLIDE_JUMP_RISING && player->state == CRASH_AIR_SPIN_STATE)
    slide->jump = SLIDE_JUMP_SPUN;
}

static slide_step StepWhileOff(crash_slide *slide, const slide_player *player) {
  SeeJump(slide, player);
  SeeSpin(slide, player);
  SeeTap(slide, player);
  if (!CanSlideFrom(player->state) || !IsAskedFor(slide, player)) { return SLIDE_CARRIES_ON; }
  return Begin(slide);
}

slide_step SlideStep(crash_slide *slide, const slide_player *player) {
  slide_step step;

  SeeFloor(slide, player);
  if (slide->phase != SLIDE_ON) { return StepWhileOff(slide, player); }
  if (player->state != CRASH_GROUND_SPIN_STATE) { /* something else took him out of it, such as dying */
    slide->phase = SLIDE_OFF;
    return SLIDE_CARRIES_ON;
  }
  slide->frames++;
  SeeTap(slide, player);
  step = StepWhileOn(slide, player);
  switch (step) {
  case SLIDE_CARRIES_ON: break;
  case SLIDE_BEGINS: return Begin(slide);
  case SLIDE_SPINS: AskForSpin(slide, player); break;
  case SLIDE_JUMPS:
    slide->phase = SLIDE_OFF;
    slide->jump = SLIDE_JUMP_RISING;
    break;
  default: slide->phase = SLIDE_OFF;
  }
  return step;
}

int SlideLiftsJump(const crash_slide *slide, const slide_player *player) {
  return slide->jump == SLIDE_JUMP_SPUN && (player->held & PAD_CROSS);
}

int32_t SlideKickedSpeed(int32_t speed) {
  return min(speed + SLIDE_KICK, SLIDE_SPEED_MAX);
}

static int32_t OverTicks(int32_t a_second, int32_t ticks) {
  return (int32_t)((int64_t)a_second * ticks / 1024);
}

int32_t SlideSpeed(int32_t speed, int steered, int32_t ticks) {
  if (steered) { return min(speed + OverTicks(SLIDE_ACCEL, ticks), SLIDE_SPEED_MAX); }
  return max(speed - OverTicks(SLIDE_DECEL, ticks), 0);
}

int32_t SlideSpinSpeed(int32_t speed, slide_hold hold, int32_t ticks) {
  if (hold == SLIDE_LET_GO) { return speed; }
  if (hold == SLIDE_HELD_BACK) { return max(speed - OverTicks(SLIDE_SPIN_DECEL, ticks), 0); }
  return min(speed + OverTicks(SLIDE_SPIN_ACCEL, ticks), SLIDE_SPIN_SPEED_MAX);
}

int32_t SlideJumpLift(int32_t ticks) {
  return OverTicks(SLIDE_SPUN_JUMP_LIFT, ticks);
}
