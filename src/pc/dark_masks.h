#ifndef _PC_DARK_MASKS_H_
#define _PC_DARK_MASKS_H_

#include <stdint.h>

/*
 * dark level masks (pc): in Lights Out and Fumbling in the Dark aku aku's mask is the only
 * light, so with death-proof gems or gemless saving a death gives back the masks crash had
 * at the checkpoint
 */
#define DARK_MASKS_STEP 0x100 /* aku aku's count goes up this much a mask */
#define DARK_MASKS_MOST 2     /* a third would make crash invincible on each respawn */

extern int DarkMasksToGiveBack(int on, uint32_t lid, uint32_t saved_count);

#endif /* _PC_DARK_MASKS_H_ */
