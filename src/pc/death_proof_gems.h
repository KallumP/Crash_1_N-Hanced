#ifndef _PC_DEATH_PROOF_GEMS_H_
#define _PC_DEATH_PROOF_GEMS_H_

#include <stdint.h>
#include "common.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * death-proof gems (pc): a death doesn't cost the box gem. the original game takes it
 * three ways, and death-proof gems undoes each:
 * - a respawn clears every box's broken and filled-in flags, so a switch hit
 *   before the checkpoint leaves its boxes as outlines. in the two dark levels an
 *   aku aku box comes back all the same, as their only light is his mask
 * - it sets the box count to 0, so the boxes broken before the checkpoint never
 *   count again
 * - at the end pad, WillC gives the gem only if death_count is 0
 */
#define DEATH_PROOF_BROKEN_BIT         0x2        /* a spawn's flag: a box broken */
#define DEATH_PROOF_FILL_BIT           0x4        /* a spawn's flag: a switch hit, or a box it filled in */
#define DEATH_PROOF_HIT_BIT            0x8        /* a spawn's flag: a checkpoint hit */
#define DEATH_PROOF_CHECKPOINT_SUBTYPE 4
#define DEATH_PROOF_AKU_AKU_SUBTYPE    9
#define DEATH_PROOF_LID_COUNT          64
#define DEATH_PROOF_SPAWN_COUNT        304        /* GOOL_SPAWN_COUNT */

enum { DEATH_PROOF_NOT_A_BOX, DEATH_PROOF_BOX, DEATH_PROOF_CHECKPOINT, DEATH_PROOF_AKU_AKU_BOX };

/* each level's spawn ids, noted as the game spawns them */
typedef struct {
  uint8_t kind[DEATH_PROOF_LID_COUNT][DEATH_PROOF_SPAWN_COUNT];
} death_proof_boxes;

/* the boxes counted since the respawn point */
typedef struct {
  uint32_t lid;
  uint8_t counted[DEATH_PROOF_SPAWN_COUNT];
} death_proof_counts;

extern uint32_t DeathProofGemsDeathsRead(int death_proof, uint32_t reader_eid, uint32_t deaths);
extern void DeathProofGemsSeeEntity(death_proof_boxes *boxes, uint32_t lid, uint32_t id, uint32_t type,
  uint32_t subtype);
extern void DeathProofGemsKeepBoxes(int death_proof, const death_proof_boxes *boxes, uint32_t lid,
  uint32_t *spawns, const uint32_t *saved_spawns);
extern void DeathProofGemsForgetCounts(death_proof_counts *counts, uint32_t lid);
extern void DeathProofGemsRestartCounts(death_proof_counts *counts, const death_proof_boxes *boxes, uint32_t lid,
  const uint32_t *saved_spawns);
extern int DeathProofGemsCountOnce(int death_proof, death_proof_counts *counts,
  const death_proof_boxes *boxes, uint32_t lid, uint32_t id);

#ifdef __cplusplus
}
#endif

#endif /* _PC_DEATH_PROOF_GEMS_H_ */
