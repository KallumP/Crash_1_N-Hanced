#ifndef _PC_GHOST_H_
#define _PC_GHOST_H_

#include "pc/gfx/pcgfx.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * a co-op player waiting to respawn is drawn as a ghost (pc): see through and
 * pale blue, pulsing between faint and bright, faster as his respawn nears
 */
#define GHOST_FAINTEST  48  /* brightness, of 256, between pulses */
#define GHOST_BRIGHTEST 160 /* brightness, of 256, at a pulse's height */
#define GHOST_PULSE_CYCLE 256 /* a pulse's length, in phase */
#define GHOST_FIRST_PULSE_FRAMES 30 /* a pulse a second at first, one more a second each second */
#define GHOST_RED_PERCENT   60 /* of his blue */
#define GHOST_GREEN_PERCENT 80

extern int GhostPulsePhase(int frames_waited);
extern int GhostPulseBrightness(int phase);
extern int GhostBrightness(int frames_waited);
extern void GhostTri(poly3i *tri, int brightness);

#ifdef __cplusplus
}
#endif

#endif /* _PC_GHOST_H_ */
