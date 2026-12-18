#include "saveanywhere.h"
#include "globals.h"

static int IsLevelEndScreen(gool_object *obj) {
  return obj->global->eid == LEVEL_END_EXEC_EID
    && obj->subtype == LEVEL_END_SCREEN_SUBTYPE;
}

static int IsBoxTallyGoingToTheMap(gool_object *obj, uint32_t state) {
  return obj->state == LEVEL_END_BOX_TALLY_STATE && state == LEVEL_END_TO_MAP_STATE;
}

uint32_t SaveAnywhereNextState(int save_anywhere, int *start_at_save,
  gool_object *obj, uint32_t state) {
  if (!save_anywhere || !IsLevelEndScreen(obj)) { return state; }
  if (*start_at_save && state == LEVEL_END_START_STATE) {
    *start_at_save = 0;
    return LEVEL_END_SAVE_SCREEN_STATE;
  }
  if (IsBoxTallyGoingToTheMap(obj, state)) { return LEVEL_END_CONTINUE_STATE; }
  return state;
}

static int IsCrash(gool_object *obj) {
  return obj->global->eid == SAVE_ANYWHERE_CRASH_EID;
}

/* the map is part of the title level */
static int IsFinishingStraightToTheMap(uint32_t next_lid, uint32_t current_game_state) {
  return next_lid == LID_TITLE && current_game_state == GAME_STATE_CONTINUE;
}

/* in co-op, both crashes leave the level */
static int IsOtherCrashLeavingTooAfterTheRedirect(int already_redirected, uint32_t next_lid) {
  return already_redirected && next_lid == LID_TITLE;
}

int ShouldOpenLevelEndScreen(int save_anywhere, int already_redirected, gool_object *obj,
  uint32_t next_lid, uint32_t current_game_state) {
  if (!save_anywhere || !IsCrash(obj)) { return 0; }
  return IsFinishingStraightToTheMap(next_lid, current_game_state)
    || IsOtherCrashLeavingTooAfterTheRedirect(already_redirected, next_lid);
}

int ShouldSaveLevelProgress(int save_anywhere, gool_object *obj, uint32_t state) {
  return save_anywhere && IsLevelEndScreen(obj) && state == LEVEL_END_SAVE_SCREEN_STATE;
}
