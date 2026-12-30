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

/* speeds as his gool code's, from crash 2's own: its crash's state 19, and its executable's movement table */
#define SLIDE_KICK      0x113000 /* gained as it begins */
#define SLIDE_SPEED_MAX 0x124f80 /* about one and a half times his run */
#define SLIDE_ACCEL     0x61a80  /* gained a second (1024 ticks) while a direction near the way he slides is held */
#define SLIDE_DECEL     0x138800 /* lost a second otherwise */
#define SLIDE_TURN      0x800    /* how fast he turns, as an angular velocity */
#define SLIDE_STEERED_MOST 0x400 /* a quarter turn: a direction further round than this doesn't steer him */

/* added to a jump out of it, so that it reaches the 3.4 boxes high crash 2's does, with jump held */
#define SLIDE_JUMP_EXTRA 212000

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
extern int32_t SlideKickedSpeed(int32_t speed);
extern int32_t SlideSpeed(int32_t speed, int steered, int32_t ticks);

#endif /* _PC_SLIDE_H_ */
