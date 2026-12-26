/*
 * what a new recording's folder starts with (pc)
 */
#include <SDL2/SDL.h>
#include "new_recording.h"
#include "card.h"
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
  char path[1024];

  ReplaySettingsFile(path, sizeof(path), replayed_path);
  settings->size = 0;
  settings->text = static_cast<char*>(SDL_LoadFile(path, &settings->size));
  if (!settings->text)
    settings->text = static_cast<char*>(SDL_LoadFile(own_path, &settings->size));
}

void ReplayedSettingsFree(replayed_settings *settings) {
  SDL_free(settings->text);
  settings->text = 0;
  settings->size = 0;
}

/* no settings are the defaults, as an empty file is */
static int WriteSettings(const char *recording_path, const replayed_settings *settings) {
  char path[1024];
  FILE *file;
  int written;

  ReplaySettingsFile(path, sizeof(path), recording_path);
  file = fopen(path, "wb");
  if (!file) { return 0; }
  written = !settings->text || fwrite(settings->text, 1, settings->size, file) == settings->size;
  return fclose(file) == 0 && written;
}

int NewRecordingCarryOn(const char *recording_path, const char *replayed_path,
  const replayed_settings *settings, const char *version) {
  char replayed_card[1024], card[1024];

  ReplayCardDir(replayed_card, sizeof(replayed_card), replayed_path);
  ReplayCardDir(card, sizeof(card), recording_path);
  CardCopyFiles(replayed_card, card);
  /* not the replayed one's version, as the rest is played on this one */
  return WriteSettings(recording_path, settings) && ReplayKeepVersion(recording_path, version);
}
