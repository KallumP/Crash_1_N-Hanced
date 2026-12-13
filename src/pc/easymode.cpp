/*
 * easy mode: a death doesn't cost the box gem
 */
#include "easymode.h"

easy_mode_boxes easy_boxes;

uint32_t EasyModeDeathsRead(int easy, uint32_t reader_eid, uint32_t deaths) {
  if (easy && reader_eid == EASY_MODE_GEM_EXEC_EID) { return 0; }
  return deaths;
}

void EasyModeSeeEntity(easy_mode_boxes *boxes, uint32_t lid, uint32_t id, uint32_t type) {
  if (lid >= EASY_MODE_LID_COUNT || id >= EASY_MODE_SPAWN_COUNT) { return; }
  boxes->is_box[lid][id] = type == EASY_MODE_BOX_TYPE;
}

/* the bits of a box a respawn cleared that it keeps from the death */
static uint32_t KeptBits(int id, int checkpoint) {
  if (id == checkpoint) { return EASY_MODE_FILL_BIT; }
  return EASY_MODE_BROKEN_BIT | EASY_MODE_FILL_BIT;
}

void EasyModeKeepBoxes(int easy, const easy_mode_boxes *boxes, uint32_t lid, int checkpoint,
  uint32_t *spawns, const uint32_t *spawns_at_death, int count) {
  int id;

  if (!easy || lid >= EASY_MODE_LID_COUNT) { return; }
  for (id=0;id<count && id<EASY_MODE_SPAWN_COUNT;id++) {
    if (boxes->is_box[lid][id])
      spawns[id] |= spawns_at_death[id] & KeptBits(id, checkpoint);
  }
}

int EasyModeRespawnBoxes(int easy, int boxes, int boxes_at_death, int has_checkpoint) {
  if (!easy) { return boxes; }
  if (has_checkpoint && boxes_at_death > 0) { return boxes_at_death - 0x100; }
  return boxes_at_death;
}
