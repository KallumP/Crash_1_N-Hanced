#ifndef _PC_DARK_LEVEL_MASKS_H_
#define _PC_DARK_LEVEL_MASKS_H_

#include <stdint.h>

#define AKU_AKU_COUNT_PER_MASK 0x100

/* in the dark levels aku aku's mask is the only light, so a death gives back the checkpoint's mask */
extern int ShouldGiveMaskBack(int death_proof, uint32_t lid, uint32_t aku_aku_count);

#endif /* _PC_DARK_LEVEL_MASKS_H_ */
