#include "slide.h"
#include "pad.h"
#include "spin.h"

#define PAD_DIRECTIONS (PAD_UP | PAD_RIGHT | PAD_DOWN | PAD_LEFT)
#define PAD_SPIN       (PAD_SQUARE | PAD_CIRCLE)

static int IsOnFoot(uint32_t state) {
  return state == CRASH_RUN_STATE || state == CRASH_STAND_STATE;
}

static int Begins(const slide_player *player) {
  return IsOnFoot(player->state) && player->on_floor
    && (player->tapped & PAD_R1) && (player->held & PAD_DIRECTIONS);
}

static slide_step Begin(crash_slide *slide) {
  slide->is_on = 1;
  slide->is_tapped = 0;
  slide->frames = 0;
  return SLIDE_BEGINS;
}

static int BeginsAnother(const crash_slide *slide, const slide_player *player) {
  return slide->is_tapped && player->on_floor && (player->held & PAD_DIRECTIONS);
}

static slide_step StepWhileOn(const crash_slide *slide, const slide_player *player) {
  if ((player->tapped & PAD_CROSS) && player->on_floor) { return SLIDE_JUMPS; }
  if ((player->tapped & PAD_SPIN) && player->spins_left > 0) { return SLIDE_SPINS; }
  if (slide->frames < SLIDE_FRAMES) { return SLIDE_CARRIES_ON; }
  if (BeginsAnother(slide, player)) { return SLIDE_BEGINS; }
  return player->on_floor ? SLIDE_ENDS_RUNNING : SLIDE_ENDS_FALLING;
}

static int IsSpinning(uint32_t state) {
  switch (state) {
  case CRASH_SPIN_CHARGE_STATE:
  case CRASH_GROUND_SPIN_STATE:
  case CRASH_GROUND_SPIN_END_STATE:
  case CRASH_AIR_SPIN_STATE:
  case CRASH_AIR_SPIN_END_STATE: return 1;
  }
  return 0;
}

static void BeginSpin(crash_slide *slide, const slide_player *player) {
  slide->is_spinning = 1;
  slide->has_spun = 0;
  slide->spin_started = player->spin_started;
}

/* it's over once he's out of it, or in another spin */
static void SeeSpin(crash_slide *slide, const slide_player *player) {
  if (!IsSpinning(player->state))
    slide->is_spinning = 0;
  if (player->spin_started == slide->spin_started) { return; }
  if (slide->has_spun)
    slide->is_spinning = 0;
  slide->has_spun = 1;
  slide->spin_started = player->spin_started;
}

slide_step SlideStep(crash_slide *slide, const slide_player *player) {
  slide_step step;

  if (!slide->is_on) {
    SeeSpin(slide, player);
    if (!Begins(player)) { return SLIDE_CARRIES_ON; }
    return Begin(slide);
  }
  if (player->state != CRASH_GROUND_SPIN_STATE) { /* something else took him out of it, such as dying */
    slide->is_on = 0;
    return SLIDE_CARRIES_ON;
  }
  slide->frames++;
  if (player->tapped & PAD_R1)
    slide->is_tapped = 1;
  step = StepWhileOn(slide, player);
  if (step == SLIDE_BEGINS) { return Begin(slide); }
  if (step != SLIDE_CARRIES_ON)
    slide->is_on = 0;
  if (step == SLIDE_SPINS)
    BeginSpin(slide, player);
  return step;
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
