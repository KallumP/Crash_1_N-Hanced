/*
 * what a new recording's folder starts with (pc)
 */
#include "new_recording.h"
#include "replay.h"

#define SAME_TIME_FOLDERS_MAX 9 /* one digit, so their names sort in the order they're made */

/* a clock put back can give a time another recording has, so its folder is numbered: 14-05-09_2 */
int NewRecordingMakeFolder(const char *dir, struct tm *start, char *path, size_t size) {
  char first[1024];
  int i;

  ReplayFolderName(first, sizeof(first), dir, start);
  snprintf(path, size, "%s", first);
  if (ReplayMakeNewDir(path)) { return 1; }
  for (i=2;i<=SAME_TIME_FOLDERS_MAX;i++) {
    snprintf(path, size, "%s_%d", first, i);
    if (ReplayMakeNewDir(path)) { return 1; }
  }
  return 0;
}

void ReplayedSettingsRead(replayed_settings *settings, const char *replayed_path, const char *own_path) {
  settings->text = 0;
  settings->size = 0;
}

void ReplayedSettingsFree(replayed_settings *settings) {
}

int NewRecordingCarryOn(const char *recording_path, const char *replayed_path,
  const replayed_settings *settings, const char *version) {
  return 0;
}
