#ifndef _PC_DEATH_PROOF_GEMS_GAME_H_
#define _PC_DEATH_PROOF_GEMS_GAME_H_

#include "death_proof_gems.h"

#ifdef __cplusplus
extern "C" {
#endif

extern death_proof_boxes death_proof_level_boxes;
extern death_proof_counts death_proof_box_counts;

/* death-proof gems, but not in a demo, which plays as it was recorded */
extern int DeathProofGemsOn(void);

#ifdef __cplusplus
}
#endif

#endif /* _PC_DEATH_PROOF_GEMS_GAME_H_ */
