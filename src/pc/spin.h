#ifndef _PC_SPIN_H_
#define _PC_SPIN_H_

#include "common.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * crash's spin (pc), as his gool code (WillC) keeps it. his spin charge is
 * frames_elapsed less his spin stamp, capped at SPIN_CHARGE_CAP. a spin needs
 * and uses SPIN_COST frames of it, so it refills a spin every 2 seconds
 */
#define SPIN_COST         60   /* frames of charge a spin uses */
#define SPIN_CHARGE_CAP   300  /* most frames of charge he keeps (5 spins) */
#define SPIN_STAMP_MEMORY 14   /* his spin stamp: memory[14] */
#define SPIN_START_MEMORY 11   /* the frame his spin started, which times its end: memory[11] */

/* his spin states, and the states they end in */
#define CRASH_GROUND_SPIN_STATE     17
#define CRASH_GROUND_SPIN_END_STATE 19 /* the animation that winds it down */
#define CRASH_AIR_SPIN_STATE        18
#define CRASH_FALL_STATE            11

/* his ground spin at a full run, in his gool code's speed units, as measured in the game */
#define CRASH_SPIN_SPEED 894140

extern int SpinsLeft(uint32_t frames_elapsed, uint32_t spin_stamp);
extern uint32_t SpinFullChargeStamp(uint32_t frames_elapsed);
extern int SpinRefillFrames(uint32_t frames_elapsed, uint32_t spin_stamp);
extern int SpinFramesAsTenths(int frames);

#ifdef __cplusplus
}
#endif

#endif /* _PC_SPIN_H_ */
