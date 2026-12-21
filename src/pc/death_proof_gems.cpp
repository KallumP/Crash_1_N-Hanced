#include <string.h>
#include "death_proof_gems.h"
#include "gool.h"

uint32_t DeathProofGemsDeathsRead(int death_proof, uint32_t reader_eid, uint32_t deaths) {
  if (death_proof && reader_eid == GOOL_CRASH_EXEC_EID) { return 0; }
  return deaths;
}

static uint8_t BoxKind(uint32_t subtype) {
  if (subtype == DEATH_PROOF_CHECKPOINT_SUBTYPE) { return DEATH_PROOF_CHECKPOINT; }
  if (subtype == DEATH_PROOF_AKU_AKU_SUBTYPE) { return DEATH_PROOF_AKU_AKU_BOX; }
  return DEATH_PROOF_BOX;
}

void DeathProofGemsSeeEntity(death_proof_boxes *boxes, uint32_t lid, uint32_t id, uint32_t type,
  uint32_t subtype) {
  if (lid >= DEATH_PROOF_LID_COUNT || id >= DEATH_PROOF_SPAWN_COUNT) { return; }
  if (type != GOOL_BOX_TYPE)
    boxes->kind[lid][id] = DEATH_PROOF_NOT_A_BOX;
  else
    boxes->kind[lid][id] = BoxKind(subtype);
}

static int IsDarkLevel(uint32_t lid) {
  return lid == LID_LIGHTSOUT || lid == LID_FUMBLINGINTHEDARK;
}

static int StaysBroken(uint8_t kind, uint32_t lid) {
  if (kind == DEATH_PROOF_AKU_AKU_BOX) { return !IsDarkLevel(lid); }
  return kind == DEATH_PROOF_BOX || kind == DEATH_PROOF_CHECKPOINT;
}

void DeathProofGemsKeepBoxes(int death_proof, const death_proof_boxes *boxes, uint32_t lid,
  uint32_t *spawns, const uint32_t *saved_spawns) {
  int id;

  if (!death_proof || lid >= DEATH_PROOF_LID_COUNT) { return; }
  for (id=0;id<DEATH_PROOF_SPAWN_COUNT;id++) {
    if (StaysBroken(boxes->kind[lid][id], lid))
      spawns[id] |= saved_spawns[id] & (DEATH_PROOF_BROKEN_BIT | DEATH_PROOF_FILL_BIT);
  }
}

void DeathProofGemsForgetCounts(death_proof_counts *counts, uint32_t lid) {
  memset(counts->counted, 0, sizeof(counts->counted));
  counts->lid = lid;
}

/* the game also gives the hit bit to a box whose pickup it remembers from an earlier visit */
static int WasCounted(uint8_t kind, uint32_t saved_spawn) {
  if (kind == DEATH_PROOF_NOT_A_BOX) { return 0; }
  if (saved_spawn & DEATH_PROOF_BROKEN_BIT) { return 1; }
  return kind == DEATH_PROOF_CHECKPOINT && (saved_spawn & DEATH_PROOF_HIT_BIT);
}

void DeathProofGemsRestartCounts(death_proof_counts *counts, const death_proof_boxes *boxes, uint32_t lid,
  const uint32_t *saved_spawns) {
  int id;

  DeathProofGemsForgetCounts(counts, lid);
  if (lid >= DEATH_PROOF_LID_COUNT) { return; }
  for (id=0;id<DEATH_PROOF_SPAWN_COUNT;id++)
    counts->counted[id] = WasCounted(boxes->kind[lid][id], saved_spawns[id]);
}

int DeathProofGemsCountOnce(int death_proof, death_proof_counts *counts,
  const death_proof_boxes *boxes, uint32_t lid, uint32_t id) {
  if (!death_proof || lid != counts->lid || lid >= DEATH_PROOF_LID_COUNT || id >= DEATH_PROOF_SPAWN_COUNT) { return 1; }
  if (!boxes->kind[lid][id]) { return 1; }
  if (counts->counted[id]) { return 0; }
  counts->counted[id] = 1;
  return 1;
}
