#ifndef _LAUNCHER_LEVEL_VERSION_H_
#define _LAUNCHER_LEVEL_VERSION_H_

/* the c1x version the level editor last saved a level on, written by
   tools/level_editor/server/levelVersion.ts */
#include <stddef.h>

#define LEVEL_VERSION_FILE "c1x_version.json"
#define LEVEL_VERSION_LABEL_MAX 32

/* file_text is the LEVEL_VERSION_FILE's text, "" when there's none */
extern void LevelVersionLabel(const char *file_text, char *label, size_t size);
/* the version itself, not the file's text, such as an online level's: "" for none */
extern void BareLevelVersionLabel(const char *text, size_t length, char *label, size_t size);

#endif /* _LAUNCHER_LEVEL_VERSION_H_ */
