/*
 * crash 2's file the slide comes from, and whether a recording's slides can be replayed without it (pc)
 */
#include <stdio.h>
#include <SDL2/SDL.h>
#include "slide_files.h"
#include "config.h"
#include "recording_files.h"
#include "settings.h"
#include "standin_model.h"

void SlideFilePath(const char *folder, char *path, size_t size) {
  player_model crash = {}, crash_2s = StandInSlideModel(&crash);
  char name[64];

  StandInSequelLevelPath(&crash_2s, name, sizeof(name));
  SDL_snprintf(path, size, "%s/%s", folder, name);
}

int SlideIsExtracted(const char *folder) {
  char path[1024];
  FILE *file;

  SlideFilePath(folder, path, sizeof(path));
  if (!(file = fopen(path, "rb"))) { return 0; }
  fclose(file);
  return 1;
}

int SlideKeepWithRecording(const char *settings_path, int could_slide) {
  FILE *file = fopen(settings_path, "ab");
  int written;

  if (!file) { return 0; }
  written = fprintf(file, "\nslide = %s\n", could_slide ? "on" : "off") > 0; /* the last of its lines counts */
  return fclose(file) == 0 && written;
}

static int ReadSlideLine(char *name, char *value, const char *path, int line_num, void *is_on) {
  if (SDL_strcasecmp(name, "slide") == 0)
    *static_cast<int*>(is_on) = SDL_strcasecmp(value, "on") == 0;
  return 1;
}

int SlideReplayNeedsFile(const char *recording_path, const char *folder) {
  char settings_path[1024];
  int is_on = 0;

  ReplaySettingsFile(settings_path, sizeof(settings_path), recording_path);
  ConfigLoad(settings_path, "setting", "name = value", ReadSlideLine, &is_on);
  return is_on && !SlideIsExtracted(folder);
}
