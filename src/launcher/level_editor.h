#ifndef _LAUNCHER_LEVEL_EDITOR_H_
#define _LAUNCHER_LEVEL_EDITOR_H_

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* version is the launcher's, "" for a dev build; 0 for a repo path that can't be quoted */
extern int LevelEditorCommand(const char *repo, const char *version, char *command,
  size_t size);
extern int FindLevelEditorAddress(const char *dev_output, char *address, size_t size);

#ifdef __cplusplus
}
#endif

#endif /* _LAUNCHER_LEVEL_EDITOR_H_ */
