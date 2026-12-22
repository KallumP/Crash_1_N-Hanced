#include <dirent.h>
#include <SDL2/SDL.h>
#include "utest.h"
#include "launcher/recording_folders.h"
#include "launcher/paths.h"
#include "test_files.h"

#define LOOSE_STAMP "2026-12-21_00-25-22"
#define LOOSE_DIR "build/test_loose_recordings"
#define LOOSE_RECORDING LOOSE_DIR "/" LOOSE_STAMP
#define KEPT_DIR LOOSE_DIR "/_valuable"

static void MakeLooseRecordingPiece(const char *dir, const char *extension, const char *text) {
  char path[256];

  snprintf(path, sizeof(path), "%s/" LOOSE_STAMP "%s", dir, extension);
  WriteWholeFile(path, text);
}

static void MakeLooseRecording(const char *dir) {
  char path[256];

  MakeLooseRecordingPiece(dir, ".inputs", "inputs");
  MakeLooseRecordingPiece(dir, ".settings", "settings");
  MakeLooseRecordingPiece(dir, ".version", "1.9");
  snprintf(path, sizeof(path), "%s/" LOOSE_STAMP ".card", dir);
  MakeFolder(path);
  MakeLooseRecordingPiece(dir, ".card/slot", "save");
}

static void StartWithAnEmptyFolder() {
  RemoveFileTree(LOOSE_DIR);
  MakeFolder("build");
  MakeFolder(LOOSE_DIR);
}

static void StartWithALooseRecording() {
  StartWithAnEmptyFolder();
  MakeLooseRecording(LOOSE_DIR);
}

static int CountEntriesIn(const char *dir) {
  DIR *folder;
  struct dirent *entry;
  int count = 0;

  folder = opendir(dir);
  if (!folder) { return 0; }
  while ((entry = readdir(folder))) {
    if (SDL_strcmp(entry->d_name, ".") != 0 && SDL_strcmp(entry->d_name, "..") != 0)
      count++;
  }
  closedir(folder);
  return count;
}

UTEST(recording_folders, a_loose_recordings_inputs_move_into_its_folder) {
  StartWithALooseRecording();
  MoveLooseRecordingsIntoFolders(LOOSE_DIR);
  ASSERT_TRUE(IsFileThere(LOOSE_RECORDING "/inputs"));
  ASSERT_FALSE(IsFileThere(LOOSE_RECORDING ".inputs"));
}

UTEST(recording_folders, a_recording_whose_settings_cant_move_keeps_its_inputs_loose_to_try_again) {
  StartWithALooseRecording();
  MakeFolder(LOOSE_RECORDING);
  MakeFolder(LOOSE_RECORDING "/settings.cfg"); /* a folder in the way, so the settings can't move */
  MoveLooseRecordingsIntoFolders(LOOSE_DIR);
  ASSERT_TRUE(IsFileThere(LOOSE_RECORDING ".inputs"));
}

UTEST(recording_folders, a_loose_recordings_settings_move_into_its_folder) {
  StartWithALooseRecording();
  MoveLooseRecordingsIntoFolders(LOOSE_DIR);
  ASSERT_TRUE(IsFileThere(LOOSE_RECORDING "/settings.cfg"));
}

UTEST(recording_folders, a_moved_recordings_settings_are_the_ones_it_was_recorded_with) {
  char *settings;

  StartWithALooseRecording();
  MoveLooseRecordingsIntoFolders(LOOSE_DIR);
  settings = ReadWholeFile(LOOSE_RECORDING "/settings.cfg");
  ASSERT_TRUE(settings != 0);
  ASSERT_STREQ("settings", settings);
  SDL_free(settings);
}

UTEST(recording_folders, a_loose_recordings_version_moves_into_its_folder) {
  StartWithALooseRecording();
  MoveLooseRecordingsIntoFolders(LOOSE_DIR);
  ASSERT_TRUE(IsFileThere(LOOSE_RECORDING "/version"));
}

UTEST(recording_folders, a_loose_recordings_card_moves_into_its_folder_with_its_saves) {
  StartWithALooseRecording();
  MoveLooseRecordingsIntoFolders(LOOSE_DIR);
  ASSERT_TRUE(IsFileThere(LOOSE_RECORDING "/card/slot"));
}

UTEST(recording_folders, a_loose_recording_without_a_version_moves_its_inputs) {
  StartWithALooseRecording();
  remove(LOOSE_RECORDING ".version");
  MoveLooseRecordingsIntoFolders(LOOSE_DIR);
  ASSERT_TRUE(IsFileThere(LOOSE_RECORDING "/inputs"));
}

UTEST(recording_folders, a_loose_recording_one_folder_down_moves_into_its_folder) {
  StartWithAnEmptyFolder();
  MakeFolder(KEPT_DIR);
  MakeLooseRecording(KEPT_DIR);
  MoveLooseRecordingsIntoFolders(LOOSE_DIR);
  ASSERT_TRUE(IsFileThere(KEPT_DIR "/" LOOSE_STAMP "/inputs"));
}

UTEST(recording_folders, a_folder_with_no_recordings_is_left_as_it_is) {
  StartWithAnEmptyFolder();
  WriteWholeFile(LOOSE_DIR "/notes.txt", "notes");
  MoveLooseRecordingsIntoFolders(LOOSE_DIR);
  ASSERT_EQ(1, CountEntriesIn(LOOSE_DIR));
}
