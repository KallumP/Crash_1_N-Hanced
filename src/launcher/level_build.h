#ifndef _LAUNCHER_LEVEL_BUILD_H_
#define _LAUNCHER_LEVEL_BUILD_H_

/*
 * building a custom level from its source in level_src/ with c1x's tools
 * (tools.h: c1x_tools build-level), so players don't need node
 */
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* what's said of a level that can't build because the game's files aren't in
   streams/ yet; the launcher's game section, at its top, says how to add them */
#define NEEDS_GAME_FILES \
  "can't be built until the game's files are added: see the top of the launcher."

/* room for a line saying why a level's build or download failed */
#define LEVEL_FAILURE_TEXT_MAX 256

/* the command building level (run in repo); 0 for no level, or a path that
   can't be quoted */
extern int BuildLevelCommand(const char *repo, const char *level, char *command,
  size_t size);

/* why level's build failed, in a line: the game's files weren't there to build
   it from, or its output says */
extern void LevelBuildFailure(const char *level, int has_game_files, char *text,
  size_t size);

#ifdef __cplusplus
}
#endif

#endif /* _LAUNCHER_LEVEL_BUILD_H_ */
