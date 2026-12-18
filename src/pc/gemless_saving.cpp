#include "gemless_saving.h"
#include "globals.h"

static int IsLevelEndScreen(gool_object *obj) {
  return obj->global->eid == LEVELEND_EXEC_EID
    && obj->subtype == LEVELEND_SCREEN_SUBTYPE;
}

static int IsBoxTallyGoingToTheMap(gool_object *obj, uint32_t state) {
  return obj->state == LEVELEND_BOX_TALLY_STATE && state == LEVELEND_TO_MAP_STATE;
}

uint32_t GemlessSavingLevelEndState(int gemless_saving, int *start_at_save_screen,
  gool_object *obj, uint32_t state) {
  if (!gemless_saving || !IsLevelEndScreen(obj)) { return state; }
  if (*start_at_save_screen && state == LEVELEND_START_STATE) {
    *start_at_save_screen = 0;
    return LEVELEND_SAVE_SCREEN_STATE;
  }
  if (IsBoxTallyGoingToTheMap(obj, state)) { return LEVELEND_CONTINUE_STATE; }
  return state;
}

static int IsCrash(gool_object *obj) {
  return obj->global->eid == GOOL_CRASH_EXEC_EID;
}

/* finishing after a death, or beating a boss, skips the level end screen; the map is part of
   the title level */
static int IsFinishingStraightToTheMap(uint32_t requested_lid, uint32_t current_game_state) {
  return requested_lid == LID_TITLE && current_game_state == GAME_STATE_CONTINUE;
}

/* in co-op, both crashes leave the level */
static int IsOtherCrashLeavingTooAfterTheRedirect(int already_redirected, uint32_t requested_lid) {
  return already_redirected && requested_lid == LID_TITLE;
}

int ShouldOpenLevelEndScreen(int gemless_saving, int already_redirected,
  gool_object *obj, uint32_t requested_lid, uint32_t current_game_state) {
  if (!gemless_saving || !IsCrash(obj)) { return 0; }
  return IsFinishingStraightToTheMap(requested_lid, current_game_state)
    || IsOtherCrashLeavingTooAfterTheRedirect(already_redirected, requested_lid);
}

int ShouldKeepMapProgress(int gemless_saving, gool_object *obj, uint32_t state) {
  return gemless_saving && IsLevelEndScreen(obj) && state == LEVELEND_SAVE_SCREEN_STATE;
}

/* the save screen only works with the memory card; a save from a custom level would record its
   progress as the main game's */
int IsGemlessSavingOn(int memory_card, int gemless_saving, int playing_demo,
  uint32_t played_lid) {
  if (!memory_card || !gemless_saving || playing_demo) { return 0; }
  return played_lid != LID_TEST;
}

uint32_t LevelPlayed(uint32_t lid, uint32_t ended_level) {
  if (lid == LID_LEVELEND) { return ended_level; }
  return lid;
}
