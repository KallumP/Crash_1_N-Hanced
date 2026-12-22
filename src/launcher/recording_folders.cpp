/*
 * moving recordings made before each was a folder into a folder each (see
 * recording_folders.h)
 */
#include <SDL2/SDL.h>
#include <dirent.h>
#include <stdio.h>
#include <sys/stat.h>
#include "recording_folders.h"
#include "paths.h"
#include "pc/recording_names.h"

static const char loose_inputs_extension[] = ".inputs";

/* when file_name is a loose recording's inputs, the recording's name: its start time */
static int LooseRecordingName(const char *file_name, char *name, size_t size) {
  size_t len, extension_len;

  len = SDL_strlen(file_name);
  extension_len = sizeof(loose_inputs_extension) - 1;
  if (len <= extension_len) { return 0; }
  if (SDL_strcmp(&file_name[len - extension_len], loose_inputs_extension) != 0) { return 0; }
  SDL_snprintf(name, size, "%.*s", static_cast<int>(len - extension_len), file_name);
  return 1;
}

static int IsFolder(const char *path) {
  struct stat st;

  return stat(path, &st) == 0 && S_ISDIR(st.st_mode);
}

static void MakeRecordingFolder(const char *path) {
#ifdef _WIN32
  mkdir(path);
#else
  mkdir(path, 0777);
#endif
}

typedef struct {
  const char *loose_extension;
  const char *name_in_folder;
} recording_piece;

static const recording_piece loose_inputs = { loose_inputs_extension, REPLAY_INPUTS_NAME };

/* the inputs aren't here: they move last, once these have, as a loose .inputs
   is what makes the launcher try a recording again */
static const recording_piece pieces_before_inputs[] = {
  { ".settings", REPLAY_SETTINGS_NAME },
  { ".version", REPLAY_VERSION_NAME },
  { ".card", REPLAY_CARD_NAME },
};

static int IsAnythingAt(const char *path) {
  struct stat st;

  return stat(path, &st) == 0;
}

/* 0 when the piece is there but couldn't be moved */
static int MoveRecordingPiece(const char *dir, const char *name, const char *folder,
  recording_piece piece) {
  char from[PATH_MAX_LEN], to[PATH_MAX_LEN];

  SDL_snprintf(from, sizeof(from), "%s/%s%s", dir, name, piece.loose_extension);
  JoinPath(to, sizeof(to), folder, piece.name_in_folder);
  if (rename(from, to) == 0) { return 1; }
  return !IsAnythingAt(from);
}

static int MovePiecesBeforeInputs(const char *dir, const char *name, const char *folder) {
  size_t i;
  int all_moved = 1;

  for (i = 0; i < SDL_arraysize(pieces_before_inputs); i++)
    all_moved = MoveRecordingPiece(dir, name, folder, pieces_before_inputs[i]) && all_moved;
  return all_moved;
}

static void MoveLooseRecording(const char *dir, const char *name) {
  char folder[PATH_MAX_LEN];

  JoinPath(folder, sizeof(folder), dir, name);
  MakeRecordingFolder(folder);
  if (MovePiecesBeforeInputs(dir, name, folder))
    MoveRecordingPiece(dir, name, folder, loose_inputs);
}

/* a recording moved while the folder is read isn't a .inputs file any more,
   so reading on past it, or over it again, moves nothing twice */
static void MoveLooseRecordingsIn(const char *dir) {
  DIR *folder;
  struct dirent *entry;
  char name[256];

  folder = opendir(dir);
  if (!folder) { return; }
  while ((entry = readdir(folder))) {
    if (LooseRecordingName(entry->d_name, name, sizeof(name)))
      MoveLooseRecording(dir, name);
  }
  closedir(folder);
}

static int IsFolderItself(const char *name) {
  return SDL_strcmp(name, ".") == 0 || SDL_strcmp(name, "..") == 0;
}

static void MoveLooseRecordingsInFoldersOf(const char *dir) {
  DIR *folder;
  struct dirent *entry;
  char path[PATH_MAX_LEN];

  folder = opendir(dir);
  if (!folder) { return; }
  while ((entry = readdir(folder))) {
    if (IsFolderItself(entry->d_name)) { continue; }
    JoinPath(path, sizeof(path), dir, entry->d_name);
    if (IsFolder(path))
      MoveLooseRecordingsIn(path);
  }
  closedir(folder);
}

void MoveLooseRecordingsIntoFolders(const char *recordings_dir) {
  MoveLooseRecordingsIn(recordings_dir);
  MoveLooseRecordingsInFoldersOf(recordings_dir);
}
