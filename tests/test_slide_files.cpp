#include <string.h>
#include <SDL2/SDL.h>
#include "utest.h"
#include "pc/settings.h"
#include "pc/slide_files.h"
#include "test_files.h"

#define TEST_REPO      "build/test_slide_files"
#define TEST_RECORDING TEST_REPO "/recording"
#define TEST_SETTINGS  TEST_RECORDING "/settings.cfg"

/* a recording with these settings, and no crash 2 file extracted */
static void StartWithRecording(const char *settings) {
  RemoveFileTree(TEST_REPO);
  MakeFolder(TEST_REPO);
  MakeFolder(TEST_RECORDING);
  WriteWholeFile(TEST_SETTINGS, settings);
}

static void ExtractSlideFile() {
  char path[256];

  MakeFolder(TEST_REPO "/streams");
  MakeFolder(TEST_REPO "/streams/crash2");
  SlideFilePath(TEST_REPO, path, sizeof(path));
  WriteWholeFile(path, "a level");
}

static int IsSlideOnInReplay() {
  int is_on;

  SettingsReset(&game_settings);
  SettingsLoadRecorded(TEST_SETTINGS);
  is_on = game_settings.slide;
  SettingsReset(&game_settings);
  return is_on;
}

UTEST(slide_files, its_file_is_in_crash_2s_folder) {
  char path[256];

  SlideFilePath("a_folder", path, sizeof(path));
  ASSERT_EQ(path, strstr(path, "a_folder/streams/crash2/s"));
}

UTEST(slide_files, it_isnt_extracted_without_its_file) {
  StartWithRecording("");
  ASSERT_FALSE(SlideIsExtracted(TEST_REPO));
}

UTEST(slide_files, it_is_extracted_with_its_file) {
  StartWithRecording("");
  ExtractSlideFile();
  ASSERT_TRUE(SlideIsExtracted(TEST_REPO));
}

UTEST(slide_files, a_recording_with_it_on_needs_its_file) {
  StartWithRecording("slide = on\n");
  ASSERT_TRUE(SlideReplayNeedsFile(TEST_RECORDING, TEST_REPO));
}

UTEST(slide_files, a_recording_with_it_on_and_its_file_there_needs_nothing) {
  StartWithRecording("slide = on\n");
  ExtractSlideFile();
  ASSERT_FALSE(SlideReplayNeedsFile(TEST_RECORDING, TEST_REPO));
}

UTEST(slide_files, a_recording_with_it_off_needs_nothing) {
  StartWithRecording("slide = off\n");
  ASSERT_FALSE(SlideReplayNeedsFile(TEST_RECORDING, TEST_REPO));
}

UTEST(slide_files, a_recording_from_before_the_slide_needs_nothing) {
  StartWithRecording("double_jump = on\n");
  ASSERT_FALSE(SlideReplayNeedsFile(TEST_RECORDING, TEST_REPO));
}

UTEST(slide_files, a_recording_from_before_the_slide_replays_without_it) {
  StartWithRecording("double_jump = on\n");
  ASSERT_FALSE(IsSlideOnInReplay());
}

UTEST(slide_files, a_recording_with_no_settings_replays_without_it) {
  StartWithRecording("");
  remove(TEST_SETTINGS);
  ASSERT_FALSE(IsSlideOnInReplay());
}

UTEST(slide_files, a_recording_made_without_its_file_replays_without_it) {
  StartWithRecording("slide = on\n");
  SlideKeepWithRecording(TEST_SETTINGS, 0);
  ASSERT_FALSE(IsSlideOnInReplay());
}

UTEST(slide_files, a_recording_made_without_its_file_needs_nothing) {
  StartWithRecording("slide = on\n");
  SlideKeepWithRecording(TEST_SETTINGS, 0);
  ASSERT_FALSE(SlideReplayNeedsFile(TEST_RECORDING, TEST_REPO));
}

UTEST(slide_files, a_recording_whose_settings_dont_list_it_replays_with_it) {
  StartWithRecording("double_jump = on\n");
  ASSERT_TRUE(SlideKeepWithRecording(TEST_SETTINGS, 1));
  ASSERT_TRUE(IsSlideOnInReplay());
}

UTEST(slide_files, noting_it_keeps_a_last_line_with_no_line_end) {
  StartWithRecording("two_players = on");
  SlideKeepWithRecording(TEST_SETTINGS, 1);
  SettingsReset(&game_settings);
  SettingsLoadRecorded(TEST_SETTINGS);
  ASSERT_TRUE(game_settings.two_players);
  SettingsReset(&game_settings);
}
