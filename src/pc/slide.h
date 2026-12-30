#ifndef _PC_SLIDE_H_
#define _PC_SLIDE_H_

#include "common.h"

/*
 * crash 2's slide: tapping r1 while running slides crash along, breaking and knocking away what he hits. a jump out of
 * it is a high one. it's played as his ground spin's state, which boxes and enemies know as an attack, with crash 2's
 * speed, length, animation and sound. circle slides in crash 2 too, but in crash 1 it already spins
 */
#define CRASH_RUN_STATE   1
#define CRASH_STAND_STATE 2
#define CRASH_JUMP_STATE  4 /* a jump from a run */

#define SLIDE_FRAMES 9 /* as long as crash 2's animation of it */

typedef struct {
  int is_on;
  int frames; /* since it began */
} crash_slide;

/* a player this frame */
typedef struct {
  uint32_t state;
  uint32_t tapped;
  uint32_t held;
  int on_floor;
  int spins_left;
} slide_player;

typedef enum {
  SLIDE_CARRIES_ON, /* or there isn't one */
  SLIDE_BEGINS,
  SLIDE_JUMPS,
  SLIDE_SPINS,
  SLIDE_ENDS_RUNNING,
  SLIDE_ENDS_FALLING,
} slide_step;

extern slide_step SlideStep(crash_slide *slide, const slide_player *player);

#endif /* _PC_SLIDE_H_ */
