/*
 * what a new recording's folder starts with (pc)
 */
#include "new_recording.h"
#include "replay.h"

int NewRecordingMakeFolder(const char *dir, struct tm *start, char *path, size_t size) {
  ReplayFolderName(path, size, dir, start);
  return ReplayMakeDir(path);
}

void ReplayedSettingsRead(replayed_settings *settings, const char *recording_path, const char *own_path) {
}

int NewRecordingKeepSettings(const char *recording_path, const replayed_settings *settings) {
  return 0;
}

void NewRecordingKeepCard(const char *recording_path, const char *replayed_path) {
}
