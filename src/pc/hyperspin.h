#ifndef _PC_HYPERSPIN_H_
#define _PC_HYPERSPIN_H_

#include "common.h"

/*
 * hyper spin (pc): tapping spin over and over speeds crash up, until he stops
 * tapping
 */
#define HYPER_SPIN_TAP_GAP 12 /* most frames between taps that keep it going */
#define HYPER_SPIN_TAPS    3  /* taps in a row that switch it on */

/* his speed is multiplied by HyperSpinSpeedScale / HYPER_SPIN_SPEED_NORMAL */
#define HYPER_SPIN_SPEED_NORMAL 256
#define HYPER_SPIN_SPEED_MAX    512 /* twice as fast */
#define HYPER_SPIN_SPEED_STEP   4   /* it builds by this each frame it's on: top speed in about 2 seconds */
#define HYPER_SPIN_SPEED_DROP   32  /* and falls by this each frame it's off */

/* crash's gool code (WillC)'s spins, and the states they run into when they end */
#define CRASH_GROUND_SPIN_STATE     17
#define CRASH_GROUND_SPIN_END_STATE 19 /* the animation that winds it down */
#define CRASH_AIR_SPIN_STATE        18
#define CRASH_FALL_STATE            11

#define HYPER_SPIN_NO_RESUME -1

typedef struct {
  int frames_since_tap;
  int taps; /* in a row, each within HYPER_SPIN_TAP_GAP of the last */
  int32_t extra_speed; /* above HYPER_SPIN_SPEED_NORMAL */
  uint32_t last_state; /* crash's state when last seen */
} hyper_spin;

extern void HyperSpinUpdate(hyper_spin *hyper, int spin_tapped);
extern int HyperSpinIsOn(const hyper_spin *hyper);
extern int32_t HyperSpinSpeedScale(const hyper_spin *hyper);
extern int HyperSpinSpinToResume(hyper_spin *hyper, uint32_t state);
extern void HyperSpinSeeState(hyper_spin *hyper, uint32_t state);
extern int HyperSpinSpinEnded(const hyper_spin *hyper, uint32_t state);

#endif /* _PC_HYPERSPIN_H_ */
