#ifndef _PC_GHOST_H_
#define _PC_GHOST_H_

#include "pc/gfx/pcgfx.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * a co-op player waiting to respawn is drawn as a ghost (pc): pale blue-white
 * and see through, pulsing between faint and clear, faster as his respawn nears
 */
#define GHOST_OPAQUE    256 /* an opacity that hides what's behind */
#define GHOST_FAINTEST  96  /* opacity between pulses */
#define GHOST_BRIGHTEST 208 /* opacity at a pulse's height */
#define GHOST_PULSE_CYCLE 256 /* a pulse's length, in phase */
#define GHOST_FIRST_PULSE_FRAMES 30 /* a pulse a second at first, one more a second each second */
#define GHOST_RED_PERCENT   60 /* of his blue */
#define GHOST_GREEN_PERCENT 80

extern int GhostPulsePhase(int frames_waited);
extern int GhostPulseBrightness(int phase);
extern int GhostOpacity(int frames_waited);
extern void GhostTri(poly3i *tri, int opacity);

#ifdef __cplusplus
}
#endif

#endif /* _PC_GHOST_H_ */
