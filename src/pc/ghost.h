#ifndef _PC_GHOST_H_
#define _PC_GHOST_H_

#include "pc/gfx/pcgfx.h"

#ifdef __cplusplus
extern "C" {
#endif

/* a co-op player waiting to respawn is a pale blue see-through ghost, pulsing faster as his respawn nears */
#define GHOST_OPACITY_SCALE 256 /* fully solid */
#define GHOST_OPACITY_MIN   96
#define GHOST_OPACITY_MAX   208
#define GHOST_PULSE_CYCLE   256 /* phase units a pulse */
#define GHOST_FIRST_PULSE_FRAMES 30 /* a pulse a second at first, one more a second each second */
#define GHOST_RED_PERCENT   60 /* of his blue */
#define GHOST_GREEN_PERCENT 80 /* of his blue */

extern int GhostPulsePhase(int frames_waited);
extern int GhostPulseOpacity(int phase);
extern int GhostOpacity(int frames_waited);
extern void GhostTri(poly3i *tri, int opacity);

#ifdef __cplusplus
}
#endif

#endif /* _PC_GHOST_H_ */
