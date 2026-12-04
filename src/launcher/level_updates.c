/*
 * the levels downloaded from mod.io that have a newer file there, as c1x's tools
 * find them (c1x_tools check-level-updates)
 */
#include <SDL2/SDL.h>
#include "level_updates.h"

int CheckLevelUpdatesCommand(const char *repo, char *command, size_t size) {
  (void)repo; (void)command; (void)size;
  return 0;
}

void FindLevelUpdates(const char *output, level_updates *updates) {
  (void)output;
  updates->count = 0;
}

int LevelUpdateId(const level_updates *updates, const char *name) {
  (void)updates; (void)name;
  return 0;
}
