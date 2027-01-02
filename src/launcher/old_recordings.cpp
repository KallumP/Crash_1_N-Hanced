/*
 * recordings from before v1.9 converted to replay in today's game
 */
#include <stdio.h>
#include <string.h>
#include <vector>
#ifdef _WIN32
#include <windows.h>
#endif
#include "old_recordings.h"
#include "paths.h"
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

void ConvertOldRecording(const char *recording_path) {
  ConvertInputs(recording_path);
}
