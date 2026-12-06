#ifndef _LAUNCHER_LEVEL_UPDATES_H_
#define _LAUNCHER_LEVEL_UPDATES_H_

/*
 * the levels downloaded from mod.io that have a newer file there, as c1x's tools
 * find them (tools.h: c1x_tools check-level-updates)
 */
#include <stddef.h>
#include "levels.h"

typedef struct {
  int count;
  char names[CUSTOM_LEVELS_MAX][SETTINGS_BOOT_LEVEL_MAX+1]; /* each level's folder */
  int ids[CUSTOM_LEVELS_MAX]; /* each level's mod's id on mod.io */
} level_updates;

/* the command checking the downloaded levels for updates (run in repo); 0 if the
   tools' path can't be quoted */
extern int CheckLevelUpdatesCommand(const char *repo, char *command, size_t size);

/* the levels in the check's output, which has a line for each:
     level update: <folder>\t<id>
   a line not all there yet, with a folder too long to keep, or without a whole
   number for an id is left out */
extern void FindLevelUpdates(const char *output, level_updates *updates);

/* what a finished check found, from its output and exit code: a check that failed
   (it couldn't reach mod.io, say) leaves updates as they were */
extern void ReadUpdateCheck(const char *output, int exit_code, level_updates *updates);

/* the mod.io id of the level called name if it has an update, or 0 */
extern int UpdatableModId(const level_updates *updates, const char *name);

#endif /* _LAUNCHER_LEVEL_UPDATES_H_ */
