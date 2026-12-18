#include "saveanywhere.h"
#include "globals.h"

static int IsLevelEndScreen(gool_object *obj) {
  return obj->global->eid == LEVEL_END_EXEC_EID
    && obj->subtype == LEVEL_END_SCREEN_SUBTYPE;
}

static int IsBoxTallyGoingToTheMap(gool_object *obj, uint32_t state) {
  return obj->state == LEVEL_END_BOX_TALLY_STATE && state == LEVEL_END_TO_MAP_STATE;
}

static int IsStartingTheBoxTally(gool_object *obj, uint32_t state) {
  return obj->state == LEVEL_END_START_STATE && state == LEVEL_END_BOX_TALLY_STATE;
}

uint32_t SaveAnywhereNextState(int save_anywhere, int *skip_box_tally,
  gool_object *obj, uint32_t state) {
  if (!save_anywhere || !IsLevelEndScreen(obj)) { return state; }
  if (*skip_box_tally && IsStartingTheBoxTally(obj, state)) {
    *skip_box_tally = 0;
    return LEVEL_END_SAVE_STATE;
  }
  if (IsBoxTallyGoingToTheMap(obj, state)) { return LEVEL_END_SAVE_STATE; }
  return state;
}

static int IsCrash(gool_object *obj) {
  return obj->global->eid == SAVE_ANYWHERE_CRASH_EID;
}

/* the map is part of the title level */
static int IsFinishingStraightToTheMap(uint32_t next_lid, uint32_t current_game_state) {
  return next_lid == LID_TITLE && current_game_state == GAME_STATE_CONTINUE;
}

int ShouldOpenLevelEndScreen(int save_anywhere, gool_object *obj,
  uint32_t next_lid, uint32_t current_game_state) {
  return save_anywhere && IsCrash(obj)
    && IsFinishingStraightToTheMap(next_lid, current_game_state);
}

int ShouldSaveLevelProgress(int save_anywhere, gool_object *obj, uint32_t state) {
  return save_anywhere && IsLevelEndScreen(obj) && state == LEVEL_END_SAVE_STATE;
}
