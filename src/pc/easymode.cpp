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
}

void EasyModeKeepBoxes(int easy, const easy_mode_boxes *boxes, uint32_t lid, int checkpoint,
  uint32_t *spawns, const uint32_t *spawns_at_death, int count) {
}

int EasyModeRespawnBoxes(int easy, int boxes, int boxes_at_death, int has_checkpoint) {
  return boxes;
}
