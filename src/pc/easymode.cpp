/*
 * easy mode: a death doesn't cost the box gem
 */
#include "easymode.h"

uint32_t EasyModeDeathsRead(int easy, uint32_t reader_eid, uint32_t deaths) {
  return deaths;
}

int EasyModeRespawnBoxes(int easy, int boxes, int checkpoint_boxes) {
  return boxes;
}

void EasyModeKeepFills(int easy, uint32_t *spawns, const uint32_t *checkpoint_spawns, int count) {
}
