#ifndef _PC_DARK_MASKS_H_
#define _PC_DARK_MASKS_H_

#include <stdint.h>

/*
 * dark level masks (pc): in Lights Out and Fumbling in the Dark aku aku's mask is the only
 * light, so with death-proof gems a death gives back the mask crash had at the checkpoint
 */
#define AKU_AKU_COUNT_PER_MASK 0x100

extern int DarkMasksGivesMaskBack(int death_proof, uint32_t lid, uint32_t aku_aku_count);

#endif /* _PC_DARK_MASKS_H_ */
