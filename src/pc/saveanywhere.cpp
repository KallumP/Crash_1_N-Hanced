/*
 * save anywhere: the level end screen offers the save screen after any level (pc).
 * see saveanywhere.h
 */
#include "saveanywhere.h"
#include "globals.h"

/* the bosses that send crash back to the map; dr. neo cortex goes on to the ending */
static const uint32_t bosses_before_the_map[] = {
  LID_PAPUPAPU,
  LID_RIPPERROO,
  LID_KOALAKONG,
  LID_PINSTRIPE,
  LID_DRNBRIO,
};

static int IsBossBeforeTheMap(uint32_t lid) {
  for (uint32_t boss : bosses_before_the_map) {
    if (lid == boss) { return 1; }
  }
  return 0;
}

static int IsLevelEndScreen(gool_object *obj) {
  return obj->global->eid == LEVEL_END_EXEC_EID
    && obj->subtype == LEVEL_END_SCREEN_SUBTYPE;
}

static int IsBoxTallyGoingToTheMap(gool_object *obj, uint32_t state) {
  return obj->state == LEVEL_END_BOX_TALLY_STATE && state == LEVEL_END_TO_MAP_STATE;
}

/* a boss level has no boxes to count */
static int IsStartingAfterABoss(gool_object *obj, uint32_t ended_level) {
  return obj->state == LEVEL_END_START_STATE && IsBossBeforeTheMap(ended_level);
}

/* the state obj goes to in place of state */
uint32_t SaveAnywhereNextState(int save_anywhere, int *skip_box_tally,
  gool_object *obj, uint32_t state) {
  if (!save_anywhere || !IsLevelEndScreen(obj)) { return state; }
  if (IsStartingAfterABoss(obj, ended_lid >> 8) || IsBoxTallyGoingToTheMap(obj, state))
    return LEVEL_END_SAVE_STATE;
  return state;
}

static int IsCrash(gool_object *obj) {
  return obj->global->eid == SAVE_ANYWHERE_CRASH_EID;
}

/* the map is part of the title level. finishing a level after a death or a
   boss skips the level end screen: crash goes straight to the map */
static int IsFinishingStraightToTheMap(uint32_t next_lid, uint32_t current_game_state) {
  return next_lid == LID_TITLE && current_game_state == GAME_STATE_CONTINUE;
}

int ShouldOpenLevelEndScreen(int save_anywhere, gool_object *obj,
  uint32_t next_lid, uint32_t current_game_state) {
  return save_anywhere && IsCrash(obj)
    && IsFinishingStraightToTheMap(next_lid, current_game_state);
}
