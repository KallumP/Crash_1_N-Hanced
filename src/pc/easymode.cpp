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

void EasyModeKeepBoxes(int easy, const easy_mode_boxes *boxes, uint32_t lid,
  uint32_t *spawns, const uint32_t *saved_spawns, int count) {
}

int EasyModeRespawnBoxes(int easy, int boxes, int saved_boxes, int saved_checkpoint) {
  return boxes;
}
