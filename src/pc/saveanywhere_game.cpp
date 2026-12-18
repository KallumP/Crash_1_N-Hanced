#include "saveanywhere_game.h"
#include "globals.h"
#include "pc/settings.h"

extern ns_struct ns;
extern lid_t next_lid;

static int level_end_starts_at_save;

/* the save screen only works with the memory card */
static int SaveAnywhereOn(void) {
  return game_settings.memory_card && game_settings.gemless_saving;
}

/* a save keeps level_count, which only a bonus round's save screen sets */
static void SaveLevelProgress(void) {
  level_count = levels_unlocked;
}

uint32_t SaveAnywhereNextLevelEndState(gool_object *obj, uint32_t state) {
  uint32_t next;

  next = SaveAnywhereNextState(SaveAnywhereOn(), &level_end_starts_at_save, obj, state);
  if (ShouldSaveLevelProgress(SaveAnywhereOn(), obj, next)) { SaveLevelProgress(); }
  return next;
}

/* as crash's own level end does: gool keeps level ids shifted 8 left, and
   GAME_STATE_CONTINUE would send the game straight on to the map */
static void GoToLevelEndScreen(void) {
  ended_lid = ns.ldat->lid << 8;
  game_state = GAME_STATE_NEW_GEM;
  next_lid = LID_LEVELEND;
  level_end_starts_at_save = 1;
}

int SentCrashToLevelEndScreen(gool_object *obj, uint32_t next_level) {
  if (!ShouldOpenLevelEndScreen(SaveAnywhereOn(), level_end_starts_at_save, obj, next_level, game_state)) { return 0; }
  GoToLevelEndScreen();
  return 1;
}
