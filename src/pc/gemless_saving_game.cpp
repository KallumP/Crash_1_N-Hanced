#include "gemless_saving_game.h"
#include "globals.h"
#include "pc/settings.h"

extern ns_struct ns;
extern lid_t next_lid;

static int level_end_starts_at_save_screen;

static int GemlessSavingOn(void) {
  uint32_t played_lid;

  played_lid = LevelPlayed(ns.ldat->lid, ended_lid >> 8);
  return IsGemlessSavingOn(game_settings.memory_card, game_settings.gemless_saving, pbak_state,
    played_lid);
}

/* the card saves level_count, which only a bonus round's save screen raises */
static void KeepMapProgressForTheSave(void) {
  level_count = levels_unlocked;
}

uint32_t GemlessSavingOnStateChange(gool_object *obj, uint32_t state) {
  int on;
  uint32_t next;

  on = GemlessSavingOn();
  next = GemlessSavingLevelEndState(on, &level_end_starts_at_save_screen, obj, state);
  if (ShouldKeepMapProgress(on, obj, next)) { KeepMapProgressForTheSave(); }
  return next;
}

static uint32_t ExecEid(gool_object *obj) {
  if (!obj->global) { return 0; }
  return obj->global->eid;
}

uint32_t GemlessSavingReadLevelCount(gool_object *reader) {
  return GemlessSavingLevelsSavedSeenBy(GemlessSavingOn(), ExecEid(reader), reader->subtype,
    level_count);
}

static void GoToLevelEndScreen(void) {
  ended_lid = ns.ldat->lid << 8;
  game_state = GAME_STATE_NEW_GEM; /* GAME_STATE_CONTINUE would skip the level end screen */
  next_lid = LID_LEVELEND;
  level_end_starts_at_save_screen = 1;
}

int TryRedirectToLevelEndScreen(gool_object *obj, uint32_t requested_lid) {
  int already_redirected;

  already_redirected = level_end_starts_at_save_screen;
  if (!ShouldOpenLevelEndScreen(GemlessSavingOn(), already_redirected, obj, requested_lid,
    game_state)) { return 0; }
  GoToLevelEndScreen();
  return 1;
}
