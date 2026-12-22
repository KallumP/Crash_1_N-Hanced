#include "utest.h"
#include "launcher/recording_folders.h"
#include "launcher/paths.h"
#include "test_files.h"

#define LOOSE_DIR "build/test_loose_recordings"
#define LOOSE_RECORDING LOOSE_DIR "/2026-12-21_00-25-22"
#define KEPT_DIR LOOSE_DIR "/_valuable"

/* a recording as the game made them before they were folders, in dir */
static void MakeLooseRecording(const char *dir) {
  char path[256];

  snprintf(path, sizeof(path), "%s/2026-12-21_00-25-22.inputs", dir);
  WriteWholeFile(path, "inputs");
  snprintf(path, sizeof(path), "%s/2026-12-21_00-25-22.settings", dir);
  WriteWholeFile(path, "settings");
  snprintf(path, sizeof(path), "%s/2026-12-21_00-25-22.version", dir);
  WriteWholeFile(path, "1.9");
  snprintf(path, sizeof(path), "%s/2026-12-21_00-25-22.card", dir);
  MakeFolder(path);
  snprintf(path, sizeof(path), "%s/2026-12-21_00-25-22.card/slot", dir);
  WriteWholeFile(path, "save");
}

static void StartWithALooseRecording() {
  RemoveFileTree(LOOSE_DIR);
  MakeFolder("build");
  MakeFolder(LOOSE_DIR);
  MakeLooseRecording(LOOSE_DIR);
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

UTEST(recording_folders, a_loose_recording_without_a_version_still_moves) {
  StartWithALooseRecording();
  remove(LOOSE_RECORDING ".version");
  MoveLooseRecordingsIntoFolders(LOOSE_DIR);
  ASSERT_TRUE(IsFileThere(LOOSE_RECORDING "/inputs"));
}

UTEST(recording_folders, a_loose_recording_one_folder_down_moves_into_its_folder) {
  RemoveFileTree(LOOSE_DIR);
  MakeFolder("build");
  MakeFolder(LOOSE_DIR);
  MakeFolder(KEPT_DIR);
  MakeLooseRecording(KEPT_DIR);
  MoveLooseRecordingsIntoFolders(LOOSE_DIR);
  ASSERT_TRUE(IsFileThere(KEPT_DIR "/2026-12-21_00-25-22/inputs"));
}

UTEST(recording_folders, a_file_that_isnt_a_recording_stays_where_it_is) {
  StartWithALooseRecording();
  WriteWholeFile(LOOSE_DIR "/notes.txt", "notes");
  MoveLooseRecordingsIntoFolders(LOOSE_DIR);
  ASSERT_TRUE(IsFileThere(LOOSE_DIR "/notes.txt"));
}
