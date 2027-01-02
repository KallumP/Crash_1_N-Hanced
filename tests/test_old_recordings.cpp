#include <stdio.h>
#include <SDL2/SDL.h>
#include "utest.h"
#include "launcher/old_recordings.h"
#include "launcher/paths.h"
#include "pc/replay.h"
#include "test_files.h"

#define OLD_DIR "build/test_old_recordings"
#define OLD_RECORDING OLD_DIR "/2026-12-03_22-22-33"
#define OLD_MAGIC 0x32434552 /* "REC2" */
#define OLD_LEVEL 0x19
#define OLD_SEED  12345
#define OLD_START 564

typedef struct {
  int32_t ticks;
  uint32_t held[PAD_PLAYER_COUNT];
} old_frame;

static const old_frame old_frames[] = {
  { 564, { 0x40000000, 0 } },
  { 598, { 0x80001000, 0x20 } },
};

#define OLD_FRAME_COUNT 2

static void StartWithAnEmptyRecording(const char *recording_path) {
  RemoveFileTree(OLD_DIR);
  MakeFolder("build");
  MakeFolder(OLD_DIR);
  MakeFolder(recording_path);
}

static void WriteInputsFile(const char *recording_path, uint32_t magic, const void *frames, size_t size) {
  replay_header header = { magic, OLD_LEVEL, OLD_SEED, OLD_START };
  char path[256];
  FILE *file;

  ReplayInputsFile(path, sizeof(path), recording_path);
  file = fopen(path, "wb");
  if (!file) { return; }
  fwrite(&header, sizeof(header), 1, file);
  fwrite(frames, 1, size, file);
  fclose(file);
}

static void MakeOldRecording(const char *recording_path) {
  StartWithAnEmptyRecording(recording_path);
  WriteInputsFile(recording_path, OLD_MAGIC, old_frames, sizeof(old_frames));
}

static size_t ReadConvertedFrames(replay_header *header, replay_frame *frames, size_t max) {
  FILE *file = fopen(OLD_RECORDING "/inputs", "rb");
  size_t count;

  if (!file) { return 0; }
  count = fread(header, sizeof(*header), 1, file) == 1 ? fread(frames, sizeof(*frames), max, file) : 0;
  fclose(file);
  return count;
}

UTEST(old_recordings, a_converted_one_can_be_played) {
  MakeOldRecording(OLD_RECORDING);
  ConvertOldRecording(OLD_RECORDING);
  ASSERT_TRUE(ReplayCanPlay(OLD_RECORDING));
}

UTEST(old_recordings, a_converted_one_starts_as_it_did) {
  replay_header header = {};
  replay_frame frames[4];

  MakeOldRecording(OLD_RECORDING);
  ConvertOldRecording(OLD_RECORDING);
  ReadConvertedFrames(&header, frames, 4);
  ASSERT_EQ(static_cast<uint32_t>(REPLAY_MAGIC), header.magic);
  ASSERT_EQ(static_cast<uint32_t>(OLD_LEVEL), header.lid);
  ASSERT_EQ(static_cast<uint32_t>(OLD_SEED), header.seed);
  ASSERT_EQ(OLD_START, header.start_ticks);
}

UTEST(old_recordings, a_converted_one_keeps_every_frames_time_and_buttons) {
  replay_header header;
  replay_frame frames[4];
  int i;

  MakeOldRecording(OLD_RECORDING);
  ConvertOldRecording(OLD_RECORDING);
  ASSERT_EQ(static_cast<size_t>(OLD_FRAME_COUNT), ReadConvertedFrames(&header, frames, 4));
  for (i=0;i<OLD_FRAME_COUNT;i++) {
    ASSERT_EQ(old_frames[i].ticks, frames[i].ticks);
    ASSERT_EQ(old_frames[i].held[0], frames[i].held[0]);
    ASSERT_EQ(old_frames[i].held[1], frames[i].held[1]);
  }
}

UTEST(old_recordings, a_converted_one_looks_straight_ahead) {
  replay_header header;
  replay_frame frames[4];

  MakeOldRecording(OLD_RECORDING);
  ConvertOldRecording(OLD_RECORDING);
  ASSERT_EQ(static_cast<size_t>(OLD_FRAME_COUNT), ReadConvertedFrames(&header, frames, 4));
  ASSERT_EQ(0, frames[1].look.yaw);
  ASSERT_EQ(0, frames[1].look.pitch);
}

UTEST(old_recordings, a_frame_cut_short_is_left_out) {
  replay_header header;
  replay_frame frames[4];

  StartWithAnEmptyRecording(OLD_RECORDING);
  WriteInputsFile(OLD_RECORDING, OLD_MAGIC, old_frames, sizeof(old_frames) - 1);
  ConvertOldRecording(OLD_RECORDING);
  ASSERT_TRUE(ReplayCanPlay(OLD_RECORDING));
  ASSERT_EQ(static_cast<size_t>(OLD_FRAME_COUNT - 1), ReadConvertedFrames(&header, frames, 4));
}

UTEST(old_recordings, one_with_no_frames_can_be_played) {
  StartWithAnEmptyRecording(OLD_RECORDING);
  WriteInputsFile(OLD_RECORDING, OLD_MAGIC, old_frames, 0);
  ConvertOldRecording(OLD_RECORDING);
  ASSERT_TRUE(ReplayCanPlay(OLD_RECORDING));
}

#define OLD_SETTINGS OLD_RECORDING "/settings.cfg"
#define OLD_VERSION  OLD_RECORDING "/version"

static void MakeOldRecordingWithSettings(const char *settings) {
  MakeOldRecording(OLD_RECORDING);
  WriteWholeFile(OLD_SETTINGS, settings);
}

static int SettingsAre(const char *expected) {
  char *settings = ReadWholeFile(OLD_SETTINGS);
  int are = settings && SDL_strcmp(settings, expected) == 0;

  SDL_free(settings);
  return are;
}

static int SettingsHaveLine(const char *line) {
  char *settings = ReadWholeFile(OLD_SETTINGS);
  int has = settings && TextHasLine(settings, line);

  SDL_free(settings);
  return has;
}

UTEST(old_recordings, settings_newer_than_one_are_off_in_it) {
  static const char *const lines[] = {
    "double_jump = off", "hyper_spin = off", "slide = off", "first_person = off", "third_person = off",
    "friendly_fire = off", "last_one_standing = off", "death_proof_gems = off", "gemless_saving = off",
  };
  size_t i;

  MakeOldRecordingWithSettings("two_players = on\n");
  ConvertOldRecording(OLD_RECORDING);
  for (i=0;i<SDL_arraysize(lines);i++)
    ASSERT_TRUE(SettingsHaveLine(lines[i]));
}

UTEST(old_recordings, its_own_settings_are_kept) {
  MakeOldRecordingWithSettings("two_players = on\n");
  ConvertOldRecording(OLD_RECORDING);
  ASSERT_TRUE(SettingsHaveLine("two_players = on"));
}

UTEST(old_recordings, its_last_setting_is_kept_without_a_line_ending) {
  MakeOldRecordingWithSettings("two_players = on");
  ConvertOldRecording(OLD_RECORDING);
  ASSERT_TRUE(SettingsHaveLine("two_players = on"));
}

UTEST(old_recordings, a_newer_setting_it_lists_is_kept) {
  MakeOldRecordingWithSettings("double_jump = on\n");
  ConvertOldRecording(OLD_RECORDING);
  ASSERT_FALSE(SettingsHaveLine("double_jump = off"));
}

UTEST(old_recordings, a_newer_setting_it_only_has_in_a_comment_is_off) {
  MakeOldRecordingWithSettings("# double_jump = on\n");
  ConvertOldRecording(OLD_RECORDING);
  ASSERT_TRUE(SettingsHaveLine("double_jump = off"));
}

/* a dev build's, between v1.8 and v1.9 */
UTEST(old_recordings, settings_newer_than_one_in_todays_format_are_off_in_it) {
  StartWithAnEmptyRecording(OLD_RECORDING);
  WriteInputsFile(OLD_RECORDING, REPLAY_MAGIC, old_frames, 0);
  WriteWholeFile(OLD_SETTINGS, "two_players = on\n");
  ConvertOldRecording(OLD_RECORDING);
  ASSERT_TRUE(SettingsHaveLine("double_jump = off"));
}

UTEST(old_recordings, converting_one_twice_writes_its_settings_once) {
  char *once;

  MakeOldRecordingWithSettings("two_players = on\n");
  ConvertOldRecording(OLD_RECORDING);
  once = ReadWholeFile(OLD_SETTINGS);
  ConvertOldRecording(OLD_RECORDING);
  ASSERT_TRUE(SettingsHaveLine("double_jump = off"));
  ASSERT_TRUE(SettingsAre(once));
  SDL_free(once);
}

/* a setting it doesn't list was its default then, as the game fills in */
UTEST(old_recordings, one_kept_with_its_version_keeps_its_settings_as_they_are) {
  MakeOldRecordingWithSettings("two_players = on\n");
  WriteWholeFile(OLD_VERSION, "1.9");
  ConvertOldRecording(OLD_RECORDING);
  ASSERT_TRUE(SettingsAre("two_players = on\n"));
}

UTEST(old_recordings, one_kept_without_settings_is_given_none) {
  MakeOldRecording(OLD_RECORDING);
  ConvertOldRecording(OLD_RECORDING);
  ASSERT_FALSE(IsFileThere(OLD_SETTINGS));
}

#define KEPT_DIR OLD_DIR "/_valuable"
#define KEPT_RECORDING KEPT_DIR "/boulders"

static void MakeKeptRecording() {
  RemoveFileTree(OLD_DIR);
  MakeFolder("build");
  MakeFolder(OLD_DIR);
  MakeFolder(KEPT_DIR);
  MakeFolder(KEPT_RECORDING);
  WriteInputsFile(KEPT_RECORDING, OLD_MAGIC, old_frames, sizeof(old_frames));
}

UTEST(old_recordings, one_in_the_recordings_folder_is_converted) {
  MakeOldRecording(OLD_RECORDING);
  ConvertOldRecordings(OLD_DIR);
  ASSERT_TRUE(ReplayCanPlay(OLD_RECORDING));
}

UTEST(old_recordings, one_in_a_folder_of_kept_ones_is_converted) {
  MakeKeptRecording();
  ConvertOldRecordings(OLD_DIR);
  ASSERT_TRUE(ReplayCanPlay(KEPT_RECORDING));
}
