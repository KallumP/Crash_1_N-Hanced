#ifndef _PC_HYPERSPIN_H_
#define _PC_HYPERSPIN_H_

#include "common.h"

/*
 * hyper spin (pc): tapping spin over and over speeds crash up, until he stops
 * tapping
 */
#define HYPER_SPIN_TAP_GAP 12 /* most frames between taps that keep it going */
#define HYPER_SPIN_TAPS    3  /* taps in a row that switch it on */

typedef struct {
  int frames_since_tap;
  int taps; /* in a row, each within HYPER_SPIN_TAP_GAP of the last */
} hyper_spin;

extern void HyperSpinUpdate(hyper_spin *hyper, int spin_tapped);
extern int HyperSpinIsOn(const hyper_spin *hyper);

#endif /* _PC_HYPERSPIN_H_ */
