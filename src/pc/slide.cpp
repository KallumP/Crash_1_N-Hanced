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

static slide_step StepWhileOn(const crash_slide *slide, const slide_player *player) {
  if ((player->tapped & PAD_CROSS) && player->on_floor) { return SLIDE_JUMPS; }
  if ((player->tapped & PAD_SPIN) && player->spins_left > 0) { return SLIDE_SPINS; }
  if (slide->frames < SLIDE_FRAMES) { return SLIDE_CARRIES_ON; }
  return player->on_floor ? SLIDE_ENDS_RUNNING : SLIDE_ENDS_FALLING;
}

slide_step SlideStep(crash_slide *slide, const slide_player *player) {
  slide_step step;

  if (!slide->is_on) {
    if (!Begins(player)) { return SLIDE_CARRIES_ON; }
    slide->is_on = 1;
    slide->frames = 0;
    return SLIDE_BEGINS;
  }
  if (player->state != CRASH_GROUND_SPIN_STATE) { /* something else took him out of it, such as dying */
    slide->is_on = 0;
    return SLIDE_CARRIES_ON;
  }
  slide->frames++;
  step = StepWhileOn(slide, player);
  if (step != SLIDE_CARRIES_ON)
    slide->is_on = 0;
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
  return 0;
}
