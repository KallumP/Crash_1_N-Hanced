/*
 * where a recording's files are, and which recording is the newest, for the game and the launcher (pc)
 */
#include <dirent.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include "recording_files.h"
#include "recording_names.h"

static void ReplayPathInFolder(char *path, size_t size, const char *folder,
  const char *name) {
  snprintf(path, size, "%s/%s", folder, name);
}

void ReplayInputsFile(char *path, size_t size, const char *recording_path) {
  ReplayPathInFolder(path, size, recording_path, REPLAY_INPUTS_NAME);
}

void ReplayCardDir(char *dir, size_t size, const char *recording_path) {
  ReplayPathInFolder(dir, size, recording_path, REPLAY_CARD_NAME);
}

void ReplaySettingsFile(char *path, size_t size, const char *recording_path) {
  ReplayPathInFolder(path, size, recording_path, REPLAY_SETTINGS_NAME);
}

void ReplayVersionFile(char *path, size_t size, const char *recording_path) {
  ReplayPathInFolder(path, size, recording_path, REPLAY_VERSION_NAME);
}

/* other folders, such as one of kept runs, sit beside the recordings */
static int IsRecordingFolder(const char *dir, const char *name) {
  char recording_path[1024], inputs_path[1024];
  struct stat st;

  ReplayPathInFolder(recording_path, sizeof(recording_path), dir, name);
  ReplayInputsFile(inputs_path, sizeof(inputs_path), recording_path);
  return stat(inputs_path, &st) == 0 && S_ISREG(st.st_mode);
}

/* find the newest recording in dir; returns 0 if there are none */
int ReplayNewestRecording(const char *dir, char *path, size_t size) {
  DIR *d;
  struct dirent *e;
  char newest[256];

  d = opendir(dir);
  if (!d) { return 0; }
  newest[0] = 0;
  while ((e = readdir(d))) {
    if (strlen(e->d_name) >= sizeof(newest)) { continue; }
    if (strcmp(e->d_name, newest) <= 0) { continue; }
    if (IsRecordingFolder(dir, e->d_name))
      strcpy(newest, e->d_name);
  }
  closedir(d);
  if (!newest[0]) { return 0; }
  ReplayPathInFolder(path, size, dir, newest);
  return 1;
}
