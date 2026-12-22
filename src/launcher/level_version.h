#ifndef _LAUNCHER_LEVEL_VERSION_H_
#define _LAUNCHER_LEVEL_VERSION_H_

/*
 * the c1x version a custom level was made on: the one the level editor last
 * saved it on, kept in a file of its own in its folder
 * (tools/level_editor/server/levelVersion.ts)
 */
#include <stddef.h>

#define LEVEL_VERSION_FILE "c1x_version.json"
#define LEVEL_VERSION_LABEL_MAX 32

/* what the launcher shows for the version of the level whose LEVEL_VERSION_FILE's
   text is file_text ("" for none), such as {"version":"1.9"}: "v1.9", "dev build",
   or "before v1.9" for one saved before the editor kept it */
extern void LevelVersionLabel(const char *file_text, char *label, size_t size);

#endif /* _LAUNCHER_LEVEL_VERSION_H_ */
