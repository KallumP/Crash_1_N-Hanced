#ifndef _PC_NEW_RECORDING_H_
#define _PC_NEW_RECORDING_H_

#include <stddef.h>
#include <time.h>

/* the text of the settings file a replay plays with */
typedef struct {
  char *text;
  size_t size;
} replayed_settings;

/* make a recording's folder in dir, named for its start time; returns 0 if it can't be made */
extern int NewRecordingMakeFolder(const char *dir, struct tm *start, char *path, size_t size);

/* the replayed recording's settings, or the player's own at own_path if it has none; free them after */
extern void ReplayedSettingsRead(replayed_settings *settings, const char *replayed_path, const char *own_path);
extern void ReplayedSettingsFree(replayed_settings *settings);

/* returns 0 if the settings or version can't be written */
extern int NewRecordingCarryOn(const char *recording_path, const char *replayed_path,
  const replayed_settings *settings, const char *version);

#endif /* _PC_NEW_RECORDING_H_ */
