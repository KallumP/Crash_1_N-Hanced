#ifndef _PC_SLIDE_H_
#define _PC_SLIDE_H_

#include "common.h"

/*
 * crash 2's slide: tapping r1 or circle while moving slides crash along, breaking and knocking away what he hits. a
 * jump out of it is a high one, and higher with a spin in it. it's played as his ground spin's state, which boxes and
 * enemies know as an attack, with crash 2's speed, length, animation and sound. circle spins in crash 1, so with no
 * direction held it's left to
 */
#define SLIDE_FRAMES 9 /* as long as crash 2's animation of it */

#define SLIDE_TAP_FRAMES 14 /* how long a tap is kept: a spin's length, and a little more */

/* uneven ground leaves him off the floor for a frame or a few: up to this many are as good as on it */
#define SLIDE_FLOOR_GRACE 5

/* speeds as his gool code's, from crash 2's own: its crash's state 19, and its executable's movement table */
#define SLIDE_KICK      0x113000 /* gained as it begins */
#define SLIDE_SPEED_MAX 0x124f80 /* about twice his run in crash 1 */
#define SLIDE_ACCEL     0x61a80  /* gained a second (1024 ticks) while a direction near the way he slides is held */
#define SLIDE_DECEL     0x138800 /* lost a second otherwise */
#define SLIDE_TURN      0x800    /* how fast he turns, as an angular velocity */
#define SLIDE_STEERED_MOST 0x400 /* a quarter turn: a direction further round than this doesn't steer him */

/* a spin out of it: crash 2's state 22, which is leant the way he goes until he's back on his feet */
#define SLIDE_SPIN_TILT      0x155    /* how far he leans: 0x1000 is a whole turn */
#define SLIDE_SPIN_SPEED_MAX 0xaae60  /* any spin's, while a direction is held */
#define SLIDE_SPIN_ACCEL     0x190000
#define SLIDE_SPIN_DECEL     0x19000

/* added to a jump out of it, so that it reaches the 3.4 boxes high crash 2's does, with jump held */
#define SLIDE_JUMP_EXTRA 212000

/*
 * upward speed added a second (1024 ticks) to that jump once he spins in it, while he rises with jump held. it takes
 * the jump 1.18 times as high, to about 4 boxes, as crash 2's does: there a held jump loses less speed in a spin (its
 * states 24 and 47)
 */
#define SLIDE_SPUN_JUMP_LIFT 407000

typedef enum {
  SLIDE_OFF,
  SLIDE_ON,
  SLIDE_SPIN_ASKED, /* a spin out of it, yet to start */
  SLIDE_SPIN_ON,
} slide_phase;

/* a jump out of it, for as long as he rises */
typedef enum {
  SLIDE_JUMP_OFF,
  SLIDE_JUMP_RISING,
  SLIDE_JUMP_SPUN, /* he has spun in it */
} slide_jump;

typedef struct {
  slide_phase phase;
  slide_jump jump;
  int frames; /* since it began */
  int tap_frames_left; /* of one made during it or a spin, for a slide as that ends */
  int frames_off_floor;
  uint32_t spin_started; /* the frame his last spin had, when last seen */
} crash_slide;

/* a player this frame */
typedef struct {
  uint32_t state;
  uint32_t tapped;
  uint32_t held;
  int on_floor;
  int is_rising;
  int spins_left;
  uint32_t spin_started; /* the frame his last spin did */
} slide_player;

typedef enum {
  SLIDE_CARRIES_ON, /* or there isn't one */
  SLIDE_BEGINS,
  SLIDE_JUMPS,
  SLIDE_SPINS,
  SLIDE_ENDS_RUNNING,
  SLIDE_ENDS_FALLING,
} slide_step;

typedef enum {
  SLIDE_LET_GO,    /* no direction held */
  SLIDE_STEERED,   /* one near the way he goes */
  SLIDE_HELD_BACK, /* one further round than SLIDE_STEERED_MOST */
} slide_hold;

/* whether the spin he's in came out of a slide */
extern int SlideIsSpin(const crash_slide *slide);
extern slide_step SlideStep(crash_slide *slide, const slide_player *player);
extern int32_t SlideKickedSpeed(int32_t speed);
extern int32_t SlideSpeed(int32_t speed, int steered, int32_t ticks);
extern int32_t SlideSpinSpeed(int32_t speed, slide_hold hold, int32_t ticks);
/* whether a jump out of it is lifted this frame, once SlideStep has seen the player */
extern int SlideLiftsJump(const crash_slide *slide, const slide_player *player);
extern int32_t SlideJumpLift(int32_t ticks);

#endif /* _PC_SLIDE_H_ */
