#ifndef _LAUNCHER_LEVEL_VERSION_H_
#define _LAUNCHER_LEVEL_VERSION_H_

/*
 * the c1x version a custom level was made on: the one the level editor last
 * saved it on, kept in its level.cfg (tools/level_editor/server/levelCfg.ts)
 */
#include <stddef.h>

#define LEVEL_VERSION_LABEL_MAX 32

/* what the launcher shows for the version of the level whose level.cfg's text
   is cfg ("" for none): "made on v1.9", "made on a dev build", or "made before
   v1.9" for one saved before the editor kept it */
extern void LevelVersionLabel(const char *cfg, char *label, size_t size);

#endif /* _LAUNCHER_LEVEL_VERSION_H_ */
