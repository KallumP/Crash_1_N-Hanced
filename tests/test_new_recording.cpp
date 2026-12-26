#include <string.h>
#include <SDL2/SDL.h>
#include "utest.h"
#include "pc/new_recording.h"
#include "test_files.h"

#define TEST_DIR "build/test_new_recordings"
#define FIRST_FOLDER TEST_DIR "/2026-10-30_14-05-09"

static struct tm StartTime() {
  struct tm start = {};

  start.tm_year = 2026 - 1900; start.tm_mon = 9; start.tm_mday = 30;
  start.tm_hour = 14; start.tm_min = 5; start.tm_sec = 9;
  return start;
}

static void StartEmpty() {
  RemoveFileTree(TEST_DIR);
  MakeFolder(TEST_DIR);
}

static int MakeAtStartTime(char *path, size_t size) {
  struct tm start = StartTime();

  return NewRecordingMakeFolder(TEST_DIR, &start, path, size);
}

UTEST(new_recording, its_folder_is_named_for_its_start_time) {
  char path[256];

  StartEmpty();
  ASSERT_TRUE(MakeAtStartTime(path, sizeof(path)));
  ASSERT_STREQ(FIRST_FOLDER, path);
}

UTEST(new_recording, a_second_with_the_same_start_time_is_numbered) {
  char path[256];

  StartEmpty();
  MakeAtStartTime(path, sizeof(path));
  ASSERT_TRUE(MakeAtStartTime(path, sizeof(path)));
  ASSERT_STREQ(FIRST_FOLDER "_2", path);
}

UTEST(new_recording, a_tenth_with_the_same_start_time_isnt_made) {
  char path[256];
  int i;

  StartEmpty();
  for (i=0;i<9;i++)
    ASSERT_TRUE(MakeAtStartTime(path, sizeof(path)));
  ASSERT_FALSE(MakeAtStartTime(path, sizeof(path)));
}

UTEST(new_recording, isnt_made_in_a_missing_folder) {
  struct tm start = StartTime();
  char path[256];

  RemoveFileTree("build/no_such_recordings");
  ASSERT_FALSE(NewRecordingMakeFolder("build/no_such_recordings", &start, path, sizeof(path)));
}

#define REPLAYED TEST_DIR "/replayed"
#define CARRIED_ON TEST_DIR "/carried_on"
#define OWN_SETTINGS TEST_DIR "/own_settings.cfg"

static int FileHasText(const char *path, const char *expected) {
  char *text;
  int same;

  text = ReadWholeFile(path);
  if (!text) { return 0; }
  same = strcmp(text, expected) == 0;
  SDL_free(text);
  return same;
}

static void MakeReplayedRecording() {
  StartEmpty();
  MakeFolder(REPLAYED);
  MakeFolder(CARRIED_ON);
  MakeFolder(REPLAYED "/card");
  WriteWholeFile(REPLAYED "/card/BASCUS-9490000123456", "a save");
  WriteWholeFile(REPLAYED "/settings.cfg", "double_jump = on\n");
  WriteWholeFile(REPLAYED "/version", "1.8");
  WriteWholeFile(OWN_SETTINGS, "two_players = on\n");
}

static int CarryOn() {
  replayed_settings settings;
  int kept;

  ReplayedSettingsRead(&settings, REPLAYED, OWN_SETTINGS);
  kept = NewRecordingCarryOn(CARRIED_ON, REPLAYED, &settings, "1.9");
  ReplayedSettingsFree(&settings);
  return kept;
}

UTEST(new_recording, a_carried_on_one_has_the_replayed_ones_settings) {
  MakeReplayedRecording();
  ASSERT_TRUE(CarryOn());
  ASSERT_TRUE(FileHasText(CARRIED_ON "/settings.cfg", "double_jump = on\n"));
}

UTEST(new_recording, a_run_replayed_without_kept_settings_carries_on_with_the_players_own) {
  MakeReplayedRecording();
  remove(REPLAYED "/settings.cfg");
  ASSERT_TRUE(CarryOn());
  ASSERT_TRUE(FileHasText(CARRIED_ON "/settings.cfg", "two_players = on\n"));
}

UTEST(new_recording, a_carried_on_one_has_the_settings_as_they_were_when_the_replay_started) {
  replayed_settings settings;

  MakeReplayedRecording();
  remove(REPLAYED "/settings.cfg");
  ReplayedSettingsRead(&settings, REPLAYED, OWN_SETTINGS);
  WriteWholeFile(OWN_SETTINGS, "two_players = off\n");
  NewRecordingCarryOn(CARRIED_ON, REPLAYED, &settings, "1.9");
  ReplayedSettingsFree(&settings);
  ASSERT_TRUE(FileHasText(CARRIED_ON "/settings.cfg", "two_players = on\n"));
}

UTEST(new_recording, with_no_settings_anywhere_a_carried_on_one_has_an_empty_settings_file) {
  MakeReplayedRecording();
  remove(REPLAYED "/settings.cfg");
  remove(OWN_SETTINGS);
  ASSERT_TRUE(CarryOn());
  ASSERT_TRUE(FileHasText(CARRIED_ON "/settings.cfg", ""));
}

UTEST(new_recording, a_carried_on_one_has_the_saves_the_replayed_one_started_with) {
  MakeReplayedRecording();
  CarryOn();
  ASSERT_TRUE(FileHasText(CARRIED_ON "/card/BASCUS-9490000123456", "a save"));
}

UTEST(new_recording, a_carried_on_one_has_the_version_its_played_on) {
  MakeReplayedRecording();
  CarryOn();
  ASSERT_TRUE(FileHasText(CARRIED_ON "/version", "1.9"));
}

UTEST(new_recording, carrying_on_in_a_missing_folder_fails) {
  MakeReplayedRecording();
  RemoveFileTree(CARRIED_ON);
  ASSERT_FALSE(CarryOn());
}
