/*
 * recordings from before v1.9 converted to replay in today's game
 */
#include <dirent.h>
#include <stdio.h>
#include <string.h>
#include <vector>
#include <SDL2/SDL.h>
#ifdef _WIN32
#include <windows.h>
#endif
#include "old_recordings.h"
#include "paths.h"
#include "text_file.h"
#include "pc/replay.h"

#define OLD_REPLAY_MAGIC 0x32434552 /* "REC2": v1.6 to v1.8 */

/* today's frame but for the look, as there was no first or third person */
typedef struct {
  int32_t ticks;
  uint32_t held[PAD_PLAYER_COUNT];
} old_replay_frame;

static replay_frame ConvertedFrame(const old_replay_frame *old) {
  replay_frame frame = {};

  frame.ticks = old->ticks;
  memcpy(frame.held, old->held, sizeof(frame.held));
  return frame;
}

/* 0 if the file isn't inputs in the old format */
static int ReadOldInputs(const char *path, replay_header *header, std::vector<replay_frame> *frames) {
  old_replay_frame old;
  FILE *file;
  int is_old;

  file = fopen(path, "rb");
  if (!file) { return 0; }
  is_old = fread(header, sizeof(*header), 1, file) == 1 && header->magic == OLD_REPLAY_MAGIC;
  while (is_old && fread(&old, sizeof(old), 1, file) == 1)
    frames->push_back(ConvertedFrame(&old));
  is_old = is_old && !ferror(file);
  fclose(file);
  return is_old;
}

static int WriteInputs(const char *path, replay_header header, const std::vector<replay_frame> &frames) {
  FILE *file;
  int written;

  file = fopen(path, "wb");
  if (!file) { return 0; }
  header.magic = REPLAY_MAGIC;
  written = fwrite(&header, sizeof(header), 1, file) == 1
    && fwrite(frames.data(), sizeof(replay_frame), frames.size(), file) == frames.size();
  return fclose(file) == 0 && written;
}

/* rename alone doesn't replace a file on windows */
static int ReplaceFileWith(const char *path, const char *new_path) {
#ifdef _WIN32
  return MoveFileExA(new_path, path, MOVEFILE_REPLACE_EXISTING) != 0;
#else
  return rename(new_path, path) == 0;
#endif
}

/* written beside the old ones, which are only replaced once it's whole */
static void ConvertInputs(const char *recording_path) {
  char path[PATH_MAX_LEN], new_path[PATH_MAX_LEN];
  replay_header header;
  std::vector<replay_frame> frames;

  ReplayInputsFile(path, sizeof(path), recording_path);
  if (!ReadOldInputs(path, &header, &frames)) { return; }
  JoinPath(new_path, sizeof(new_path), recording_path, "inputs.converted");
  if (!WriteInputs(new_path, header, frames) || !ReplaceFileWith(path, new_path))
    remove(new_path);
}

/* the settings v1.9 and v1.10 added that change how a run plays out: most are on by default */
static const char *const newer_settings[] = {
  "double_jump", "hyper_spin", "slide", "first_person", "third_person", "friendly_fire", "last_one_standing",
  "death_proof_gems", "gemless_saving",
};

static int IsSettingIn(const char *settings, const char *name) {
  const char *line, *next, *end;
  char value[128];

  for (line = settings; *line; line = next) {
    end = EndOfLine(line, &next);
    if (ConfigLineValue(line, end - line, name, value, sizeof(value))) { return 1; }
  }
  return 0;
}

/* a line turning off each newer setting that settings doesn't list; no text if it lists them all */
static text_builder MissingSettingsOff(const char *settings) {
  text_builder lines = {};
  size_t i;

  for (i = 0; i < SDL_arraysize(newer_settings); i++) {
    if (IsSettingIn(settings, newer_settings[i])) { continue; }
    AppendString(&lines, newer_settings[i]);
    AppendString(&lines, " = off\n");
  }
  return lines;
}

static void AppendLinesToFile(const char *path, const char *lines) {
  FILE *file;

  file = fopen(path, "ab");
  if (!file) { return; }
  fprintf(file, "\n%s", lines); /* its last line may have no ending */
  fclose(file);
}

static void TurnOffNewerSettings(const char *recording_path) {
  char path[PATH_MAX_LEN], *settings;
  text_builder lines;

  ReplaySettingsFile(path, sizeof(path), recording_path);
  settings = ReadWholeFile(path);
  if (!settings) { return; }
  lines = MissingSettingsOff(settings);
  if (lines.data)
    AppendLinesToFile(path, lines.data);
  SDL_free(lines.data);
  SDL_free(settings);
}

/* v1.9 was the first to keep its version with a recording */
static int IsFromBeforeVersions(const char *recording_path) {
  char path[PATH_MAX_LEN];

  ReplayVersionFile(path, sizeof(path), recording_path);
  return !IsFileThere(path);
}

void ConvertOldRecording(const char *recording_path) {
  if (!IsFromBeforeVersions(recording_path)) { return; }
  TurnOffNewerSettings(recording_path);
  ConvertInputs(recording_path);
}

static int IsRecording(const char *folder) {
  char path[PATH_MAX_LEN];

  ReplayInputsFile(path, sizeof(path), folder);
  return IsFileThere(path);
}

typedef void (*folder_fn)(const char *folder);

static void ForEachFolderIn(const char *dir, folder_fn visit) {
  DIR *d;
  struct dirent *entry;
  char path[PATH_MAX_LEN];

  d = opendir(dir);
  if (!d) { return; }
  while ((entry = readdir(d))) {
    if (IsDotEntry(entry->d_name)) { continue; }
    JoinPath(path, sizeof(path), dir, entry->d_name);
    if (IsFolder(path)) { visit(path); }
  }
  closedir(d);
}

static void ConvertIfRecording(const char *folder) {
  if (IsRecording(folder)) { ConvertOldRecording(folder); }
}

static void ConvertRecordingOrThoseIn(const char *folder) {
  if (IsRecording(folder))
    ConvertOldRecording(folder);
  else
    ForEachFolderIn(folder, ConvertIfRecording);
}

void ConvertOldRecordings(const char *recordings_dir) {
  ForEachFolderIn(recordings_dir, ConvertRecordingOrThoseIn);
}
