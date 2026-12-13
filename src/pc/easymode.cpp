/*
 * easy mode: a death doesn't cost the box gem
 */
#include <string.h>
#include "easymode.h"

easy_mode_boxes easy_boxes;
easy_mode_counts easy_counts;

uint32_t EasyModeDeathsRead(int easy, uint32_t reader_eid, uint32_t deaths) {
  if (easy && reader_eid == EASY_MODE_GEM_EXEC_EID) { return 0; }
  return deaths;
}

void EasyModeSeeEntity(easy_mode_boxes *boxes, uint32_t lid, uint32_t id, uint32_t type,
  uint32_t subtype) {
  if (lid >= EASY_MODE_LID_COUNT || id >= EASY_MODE_SPAWN_COUNT) { return; }
  boxes->kind[lid][id] = type == EASY_MODE_BOX_TYPE ? EASY_MODE_BOX : EASY_MODE_NOT_A_BOX;
}

void EasyModeKeepBoxes(int easy, const easy_mode_boxes *boxes, uint32_t lid,
  uint32_t *spawns, const uint32_t *saved_spawns, int count) {
  int id;

  if (!easy || lid >= EASY_MODE_LID_COUNT) { return; }
  for (id=0;id<count && id<EASY_MODE_SPAWN_COUNT;id++) {
    if (boxes->kind[lid][id])
      spawns[id] |= saved_spawns[id] & (EASY_MODE_BROKEN_BIT | EASY_MODE_FILL_BIT);
  }
}

int EasyModeRespawnBoxes(int easy, int boxes, int saved_boxes) {
  return easy ? saved_boxes : boxes;
}

void EasyModeForgetCounts(easy_mode_counts *counts, uint32_t lid) {
  memset(counts->counted, 0, sizeof(counts->counted));
  counts->lid = lid;
}

void EasyModeCountFrom(easy_mode_counts *counts, const easy_mode_boxes *boxes, uint32_t lid,
  const uint32_t *saved_spawns, int count) {
  int id;

  EasyModeForgetCounts(counts, lid);
  if (lid >= EASY_MODE_LID_COUNT) { return; }
  for (id=0;id<count && id<EASY_MODE_SPAWN_COUNT;id++)
    counts->counted[id] = boxes->kind[lid][id] && (saved_spawns[id] & (EASY_MODE_BROKEN_BIT | EASY_MODE_HIT_BIT));
}

int EasyModeCounts(int easy, easy_mode_counts *counts, const easy_mode_boxes *boxes, uint32_t lid,
  uint32_t id) {
  if (!easy || lid != counts->lid || lid >= EASY_MODE_LID_COUNT || id >= EASY_MODE_SPAWN_COUNT) { return 1; }
  if (!boxes->kind[lid][id]) { return 1; }
  if (counts->counted[id]) { return 0; }
  counts->counted[id] = 1;
  return 1;
}
