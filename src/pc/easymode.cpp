/*
 * easy mode: a death doesn't cost the box gem
 */
#include "easymode.h"

uint32_t EasyModeDeathsRead(int easy, uint32_t reader_eid, uint32_t deaths) {
  if (easy && reader_eid == EASY_MODE_GEM_EXEC_EID) { return 0; }
  return deaths;
}

int EasyModeRespawnBoxes(int easy, int boxes, int checkpoint_boxes) {
  return easy ? checkpoint_boxes : boxes;
}

void EasyModeKeepFills(int easy, uint32_t *spawns, const uint32_t *checkpoint_spawns, int count) {
  int i;

  if (!easy) { return; }
  for (i=0;i<count;i++)
    spawns[i] |= checkpoint_spawns[i] & EASY_MODE_FILL_BIT;
}
