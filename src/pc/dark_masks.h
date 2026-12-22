#ifndef _PC_DARK_MASKS_H_
#define _PC_DARK_MASKS_H_

#include <stdint.h>

/*
 * dark level masks (pc): in Lights Out and Fumbling in the Dark aku aku's mask is the only
 * light, so with death-proof gems a death gives back the masks crash had
 * at the checkpoint
 */
#define DARK_MASKS_STEP 0x100 /* aku aku's count goes up this much a mask */
#define DARK_MASKS_MOST 2     /* a third would make crash invincible on each respawn */

#define AKU_AKU_COUNT_PER_MASK 0x100

extern int DarkMasksToGiveBack(int on, uint32_t lid, uint32_t saved_count);
extern int DarkMasksGivesMaskBack(int death_proof, uint32_t lid, uint32_t aku_aku_count);

#endif /* _PC_DARK_MASKS_H_ */
