/*
 * save anywhere: the level end screen offers the save screen after any level (pc). see saveanywhere.h
 */
#include "saveanywhere.h"

static int IsLevelEndScreen(gool_object *obj) {
  return obj->global->eid == LEVEL_END_EXEC_EID && obj->subtype == LEVEL_END_SCREEN_SUBTYPE;
}

static int IsBoxTallyGoingToTheMap(gool_object *obj, uint32_t state) {
  return obj->state == LEVEL_END_BOX_TALLY_STATE && state == LEVEL_END_TO_MAP_STATE;
}

/* the state obj goes to in place of state */
uint32_t SaveAnywhereNextState(int save_anywhere, gool_object *obj, uint32_t state) {
  if (save_anywhere && IsLevelEndScreen(obj) && IsBoxTallyGoingToTheMap(obj, state))
    return LEVEL_END_SAVE_STATE;
  return state;
}

int SaveAnywhereSendsBossToLevelEnd(int save_anywhere, gool_object *obj, uint32_t lid,
  uint32_t next_lid) {
  return 0;
}
