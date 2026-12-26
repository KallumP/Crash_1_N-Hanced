#include <string.h>
#include "launcher/paths.h"
#include "utest.h"
#include "pc/replay.h"
#include "pc/pad.h"
#include "pc/time.h"
#include "pc/pace.h"
#include "test_files.h"

#define TEST_RECORDING "build/test_replay"
#define TEST_RECORDING_INPUTS TEST_RECORDING "/inputs"
#define TEST_CARRIED_ON "build/test_replay_carried_on"
#define TEST_CARRIED_ON_INPUTS TEST_CARRIED_ON "/inputs"
#define RECORDED_LEVEL 0x19 /* any level id; the replay must start in the same one */
#define OTHER_LEVEL    0x09
#define RECORDED_SEED  12345

extern uint8_t keys[512]; /* defined in test_pad.cpp */

/* read back an inputs file's header and up to max frames; returns the frame count */
static int ReadInputs(const char *path, replay_header *header, replay_frame *frames, int max) {
  FILE *file;
  int count;

  file = fopen(path, "rb");
  if (!file) { return -1; }
  if (fread(header, sizeof(replay_header), 1, file) != 1) { fclose(file); return -1; }
  count = (int)fread(frames, sizeof(replay_frame), max, file);
  fclose(file);
  return count;
}

static int ReadTestRecording(replay_header *header, replay_frame *frames, int max) {
  return ReadInputs(TEST_RECORDING_INPUTS, header, frames, max);
}

/* the test recording's folder made, and no replay or recording left open or keys held by a test that failed part way */
static void StartClean() {
  MakeFolder(TEST_RECORDING);
  RemoveFileTree(TEST_CARRIED_ON);
  ReplaySetCarryOnFolder(0);
  ReplayStop();
  memset(keys, 0, sizeof(keys));
  PadResetBindings();
}

UTEST(replay, start_recording_fixes_the_clock_and_writes_the_header) {
  replay_header header;
  replay_frame frames[1];

  StartClean();
  ASSERT_EQ(1, ReplayStart(TEST_RECORDING, REPLAY_RECORD, RECORDED_LEVEL, RECORDED_SEED));
  ASSERT_TRUE(TimeIsFixed());
  ReplayStop();
  ASSERT_EQ(0, ReadTestRecording(&header, frames, 1));
  ASSERT_EQ((uint32_t)REPLAY_MAGIC, header.magic);
  ASSERT_EQ((uint32_t)RECORDED_LEVEL, header.lid);
  ASSERT_EQ((uint32_t)RECORDED_SEED, header.seed);
}

UTEST(replay, each_update_records_the_clock_and_the_buttons_held) {
  replay_header header;
  replay_frame frames[3];
  int32_t start;

  StartClean();
  ASSERT_EQ(1, ReplayStart(TEST_RECORDING, REPLAY_RECORD, RECORDED_LEVEL, RECORDED_SEED));
  start = GetTicksElapsed();
  keys[SDL_SCANCODE_SPACE] = 1;
  ReplayUpdate();
  keys[SDL_SCANCODE_SPACE] = 0;
  TimeAdvance(FRAME_TICKS);
  ReplayUpdate();
  ReplayStop();
  ASSERT_EQ(2, ReadTestRecording(&header, frames, 3));
  ASSERT_EQ(start, header.start_ticks);
  ASSERT_EQ(start, frames[0].ticks);
  ASSERT_EQ((uint32_t)PAD_CROSS << 16, frames[0].held[PAD_PLAYER_ONE]);
  ASSERT_EQ(start + FRAME_TICKS, frames[1].ticks);
  ASSERT_EQ(0u, frames[1].held[PAD_PLAYER_ONE]);
}

UTEST(replay, each_update_records_player_twos_buttons) {
  replay_header header;
  replay_frame frames[1];

  StartClean();
  ASSERT_EQ(1, ReplayStart(TEST_RECORDING, REPLAY_RECORD, RECORDED_LEVEL, RECORDED_SEED));
  keys[SDL_SCANCODE_KP_0] = 1;
  ReplayUpdate();
  keys[SDL_SCANCODE_KP_0] = 0;
  ReplayStop();
  ASSERT_EQ(1, ReadTestRecording(&header, frames, 1));
  ASSERT_EQ(0u, frames[0].held[PAD_PLAYER_ONE]);
  ASSERT_EQ((uint32_t)PAD_CROSS, frames[0].held[PAD_PLAYER_TWO]);
}

UTEST(replay, each_update_records_the_look_set_for_it) {
  replay_header header;
  replay_frame frames[1];
  replay_look look = { .yaw = 0x123, .pitch = -0x45 };

  StartClean();
  ASSERT_EQ(1, ReplayStart(TEST_RECORDING, REPLAY_RECORD, RECORDED_LEVEL, RECORDED_SEED));
  ReplaySetLook(look);
  ReplayUpdate();
  ReplayStop();
  ASSERT_EQ(1, ReadTestRecording(&header, frames, 1));
  ASSERT_EQ(0x123, frames[0].look.yaw);
  ASSERT_EQ(-0x45, frames[0].look.pitch);
}

UTEST(replay, replay_gives_back_the_recorded_look) {
  replay_look look = { .yaw = 0x123, .pitch = -0x45 };
  replay_look replayed = { 0 };

  StartClean();
  ReplayStart(TEST_RECORDING, REPLAY_RECORD, RECORDED_LEVEL, RECORDED_SEED);
  ReplaySetLook(look);
  ReplayUpdate();
  ReplayStop();
  ASSERT_EQ(1, ReplayStart(TEST_RECORDING, REPLAY_PLAY, RECORDED_LEVEL, RECORDED_SEED));
  ReplayUpdate();
  ASSERT_TRUE(ReplayLook(&replayed));
  ASSERT_EQ(0x123, replayed.yaw);
  ASSERT_EQ(-0x45, replayed.pitch);
  ReplayStop();
}

UTEST(replay, theres_no_look_from_a_replay_while_recording) {
  replay_look replayed;

  StartClean();
  ASSERT_EQ(1, ReplayStart(TEST_RECORDING, REPLAY_RECORD, RECORDED_LEVEL, RECORDED_SEED));
  ReplayUpdate();
  ASSERT_FALSE(ReplayLook(&replayed));
  ReplayStop();
}

UTEST(replay, stopping_goes_back_to_the_real_clock) {
  StartClean();
  ASSERT_EQ(1, ReplayStart(TEST_RECORDING, REPLAY_RECORD, RECORDED_LEVEL, RECORDED_SEED));
  ReplayStop();
  ASSERT_FALSE(TimeIsFixed());
}

/* record frames holding each of held[] in turn */
static void Record(uint32_t lid, SDL_Scancode *held, int count) {
  int i;

  StartClean();
  ReplayStart(TEST_RECORDING, REPLAY_RECORD, lid, RECORDED_SEED);
  for (i=0;i<count;i++) {
    memset(keys, 0, sizeof(keys));
    if (held[i]) { keys[held[i]] = 1; }
    ReplayUpdate();
    TimeWaitFrame(FRAME_TICKS);
  }
  ReplayStop();
  memset(keys, 0, sizeof(keys));
}

UTEST(replay, replay_feeds_the_recorded_buttons_instead_of_the_keyboard) {
  SDL_Scancode held[2] = { SDL_SCANCODE_SPACE, SDL_SCANCODE_UNKNOWN };

  Record(RECORDED_LEVEL, held, 2);
  ASSERT_EQ(1, ReplayStart(TEST_RECORDING, REPLAY_PLAY, RECORDED_LEVEL, RECORDED_SEED));
  keys[SDL_SCANCODE_LEFT] = 1; /* ignored while replaying */
  ReplayUpdate();
  ASSERT_EQ((uint32_t)PAD_CROSS << 16, SwPadRead(0));
  TimeWaitFrame(FRAME_TICKS);
  ReplayUpdate();
  ASSERT_EQ(0u, SwPadRead(0));
  ReplayStop();
  keys[SDL_SCANCODE_LEFT] = 0;
}

UTEST(replay, replay_feeds_player_two_the_recorded_buttons_instead_of_the_keyboard) {
  SDL_Scancode held[2] = { SDL_SCANCODE_KP_0, SDL_SCANCODE_UNKNOWN };

  Record(RECORDED_LEVEL, held, 2);
  ASSERT_EQ(1, ReplayStart(TEST_RECORDING, REPLAY_PLAY, RECORDED_LEVEL, RECORDED_SEED));
  keys[SDL_SCANCODE_KP_4] = 1;
  ReplayUpdate();
  ASSERT_EQ((uint32_t)PAD_CROSS, SwPadRead(1));
  TimeWaitFrame(FRAME_TICKS);
  ReplayUpdate();
  ASSERT_EQ(0u, SwPadRead(1));
  ReplayStop();
  keys[SDL_SCANCODE_KP_4] = 0;
}

UTEST(replay, a_pad_beyond_the_recorded_ones_reads_nothing_from_the_replay) {
  SDL_Scancode held[1] = { SDL_SCANCODE_SPACE };
  uint32_t replayed;

  Record(RECORDED_LEVEL, held, 1);
  ASSERT_EQ(1, ReplayStart(TEST_RECORDING, REPLAY_PLAY, RECORDED_LEVEL, RECORDED_SEED));
  ReplayUpdate();
  ASSERT_FALSE(ReplayHeld(PAD_PLAYER_COUNT, &replayed));
  ReplayStop();
}

UTEST(replay, replay_starts_on_the_fixed_clock_at_the_recorded_time) {
  SDL_Scancode held[1] = { SDL_SCANCODE_UNKNOWN };
  replay_header header;
  replay_frame frames[1];

  Record(RECORDED_LEVEL, held, 1);
  ASSERT_EQ(1, ReadTestRecording(&header, frames, 1));
  SetTicksElapsed(header.start_ticks + 1000);
  ASSERT_EQ(1, ReplayStart(TEST_RECORDING, REPLAY_PLAY, RECORDED_LEVEL, RECORDED_SEED));
  ASSERT_TRUE(TimeIsFixed());
  ASSERT_EQ(header.start_ticks, GetTicksElapsed());
  ReplayStop();
}

UTEST(replay, keyboard_and_real_clock_take_over_at_the_end_of_the_recording) {
  SDL_Scancode held[1] = { SDL_SCANCODE_SPACE };

  Record(RECORDED_LEVEL, held, 1);
  ASSERT_EQ(1, ReplayStart(TEST_RECORDING, REPLAY_PLAY, RECORDED_LEVEL, RECORDED_SEED));
  ReplayUpdate(); /* the only recorded frame */
  ASSERT_EQ((uint32_t)PAD_CROSS << 16, SwPadRead(0));
  TimeWaitFrame(FRAME_TICKS);
  keys[SDL_SCANCODE_A] = 1;
  ReplayUpdate(); /* past the end */
  ASSERT_EQ((uint32_t)PAD_LEFT << 16, SwPadRead(0));
  ASSERT_FALSE(TimeIsFixed());
  keys[SDL_SCANCODE_A] = 0;
}

static char carried_on_from[256];

static int MakeCarriedOnFolder(const char *replayed_path, char *path, size_t size) {
  snprintf(carried_on_from, sizeof(carried_on_from), "%s", replayed_path);
  RemoveFileTree(TEST_CARRIED_ON);
  MakeFolder(TEST_CARRIED_ON);
  snprintf(path, size, "%s", TEST_CARRIED_ON);
  return 1;
}

static void ReplayRecordedFrames(int recorded_count) {
  int i;

  ReplaySetCarryOnFolder(MakeCarriedOnFolder);
  ReplayStart(TEST_RECORDING, REPLAY_PLAY, RECORDED_LEVEL, RECORDED_SEED);
  for (i=0;i<recorded_count;i++) {
    ReplayUpdate();
    TimeAdvance(FRAME_TICKS);
  }
}

static void ReplayThenPlayLeft(int recorded_count) {
  ReplayRecordedFrames(recorded_count);
  keys[SDL_SCANCODE_A] = 1;
  ReplayUpdate();
  keys[SDL_SCANCODE_A] = 0;
}

/* a frame with both players' buttons held and the look turned */
static void RecordFullFrame() {
  replay_look look = { .yaw = 0x123, .pitch = -0x45 };

  StartClean();
  ReplayStart(TEST_RECORDING, REPLAY_RECORD, RECORDED_LEVEL, RECORDED_SEED);
  ReplaySetLook(look);
  keys[SDL_SCANCODE_SPACE] = 1;
  keys[SDL_SCANCODE_KP_0] = 1;
  ReplayUpdate();
  keys[SDL_SCANCODE_SPACE] = 0;
  keys[SDL_SCANCODE_KP_0] = 0;
  ReplayStop();
}

UTEST(replay, a_carried_on_recording_starts_with_the_replayed_frames) {
  replay_header header;
  replay_frame recorded[1], carried_on[2];

  RecordFullFrame();
  ReplayThenPlayLeft(1);
  ReplayStop();
  ASSERT_EQ(1, ReadTestRecording(&header, recorded, 1));
  ASSERT_EQ(2, ReadInputs(TEST_CARRIED_ON_INPUTS, &header, carried_on, 2));
  ASSERT_EQ(0, memcmp(&recorded[0], &carried_on[0], sizeof(replay_frame)));
}

UTEST(replay, buttons_played_after_a_replay_are_recorded_after_the_replayed_ones) {
  SDL_Scancode held[2] = { SDL_SCANCODE_SPACE, SDL_SCANCODE_UNKNOWN };
  replay_header header;
  replay_frame frames[4];

  Record(RECORDED_LEVEL, held, 2);
  ReplayThenPlayLeft(2);
  ReplayStop();
  ASSERT_EQ(3, ReadInputs(TEST_CARRIED_ON_INPUTS, &header, frames, 4));
  ASSERT_EQ((uint32_t)PAD_LEFT << 16, frames[2].held[PAD_PLAYER_ONE]);
}

UTEST(replay, the_clock_carries_on_from_a_replay) {
  SDL_Scancode held[1] = { SDL_SCANCODE_SPACE };
  replay_header header;
  replay_frame frames[2];

  Record(RECORDED_LEVEL, held, 1);
  ReplayThenPlayLeft(1);
  ReplayStop();
  ASSERT_EQ(2, ReadInputs(TEST_CARRIED_ON_INPUTS, &header, frames, 2));
  ASSERT_EQ(frames[0].ticks + FRAME_TICKS, frames[1].ticks);
}

UTEST(replay, a_carried_on_recording_has_the_replayed_ones_header) {
  SDL_Scancode held[1] = { SDL_SCANCODE_SPACE };
  replay_header recorded, carried_on;
  replay_frame frames[2];

  Record(RECORDED_LEVEL, held, 1);
  ReplayThenPlayLeft(1);
  ReplayStop();
  ASSERT_EQ(1, ReadTestRecording(&recorded, frames, 2));
  ASSERT_EQ(2, ReadInputs(TEST_CARRIED_ON_INPUTS, &carried_on, frames, 2));
  ASSERT_EQ(0, memcmp(&recorded, &carried_on, sizeof(replay_header)));
}

UTEST(replay, a_carried_on_run_stays_on_the_fixed_clock) {
  SDL_Scancode held[1] = { SDL_SCANCODE_SPACE };

  Record(RECORDED_LEVEL, held, 1);
  ReplayThenPlayLeft(1);
  ASSERT_TRUE(TimeIsFixed());
  ReplayStop();
}

UTEST(replay, the_folder_to_carry_on_in_is_made_for_the_replayed_recording) {
  SDL_Scancode held[1] = { SDL_SCANCODE_SPACE };

  carried_on_from[0] = 0;
  Record(RECORDED_LEVEL, held, 1);
  ReplayThenPlayLeft(1);
  ReplayStop();
  ASSERT_STREQ(TEST_RECORDING, carried_on_from);
}

UTEST(replay, a_frame_cut_short_by_a_crash_isnt_carried_on) {
  SDL_Scancode held[1] = { SDL_SCANCODE_SPACE };
  replay_header header;
  replay_frame frames[3];
  FILE *file;

  Record(RECORDED_LEVEL, held, 1);
  file = fopen(TEST_RECORDING_INPUTS, "ab");
  ASSERT_TRUE(file != 0);
  fputs("cut", file);
  fclose(file);
  ReplayThenPlayLeft(1);
  ReplayStop();
  ASSERT_EQ(2, ReadInputs(TEST_CARRIED_ON_INPUTS, &header, frames, 3));
  ASSERT_EQ((uint32_t)PAD_LEFT << 16, frames[1].held[PAD_PLAYER_ONE]);
}

UTEST(replay, the_first_frame_after_a_replay_is_recorded_with_the_replays_last_look) {
  replay_look recorded = { .yaw = 0x123, .pitch = -0x45 };
  replay_look other = { 0 };
  replay_header header;
  replay_frame frames[2];

  StartClean();
  ReplayStart(TEST_RECORDING, REPLAY_RECORD, RECORDED_LEVEL, RECORDED_SEED);
  ReplaySetLook(recorded);
  ReplayUpdate();
  ReplayStop();
  ReplaySetLook(other);
  ReplayThenPlayLeft(1);
  ReplayStop();
  ASSERT_EQ(2, ReadInputs(TEST_CARRIED_ON_INPUTS, &header, frames, 2));
  ASSERT_EQ(0x123, frames[1].look.yaw);
  ASSERT_EQ(-0x45, frames[1].look.pitch);
}

static int CantMakeFolder(const char *, char *, size_t) {
  return 0;
}

UTEST(replay, a_replay_with_no_folder_to_carry_on_in_ends_on_the_real_clock) {
  SDL_Scancode held[1] = { SDL_SCANCODE_UNKNOWN };

  Record(RECORDED_LEVEL, held, 1);
  ReplaySetCarryOnFolder(CantMakeFolder);
  ReplayStart(TEST_RECORDING, REPLAY_PLAY, RECORDED_LEVEL, RECORDED_SEED);
  ReplayUpdate(); /* the only recorded frame */
  keys[SDL_SCANCODE_A] = 1;
  ReplayUpdate(); /* past the end */
  keys[SDL_SCANCODE_A] = 0;
  ASSERT_FALSE(TimeIsFixed());
}

UTEST(replay, a_carried_on_recording_has_the_clock_the_replay_reached) {
  SDL_Scancode held[2] = { SDL_SCANCODE_UNKNOWN, SDL_SCANCODE_UNKNOWN };
  replay_header header;
  replay_frame frames[2];
  int32_t reached;

  Record(RECORDED_LEVEL, held, 2);
  ReplayRecordedFrames(1);
  TimeAdvance(FRAME_TICKS); /* a frame out of step with the recording */
  reached = GetTicksElapsed();
  ReplayUpdate();
  keys[SDL_SCANCODE_A] = 1;
  ReplayUpdate(); /* past the end */
  keys[SDL_SCANCODE_A] = 0;
  ReplayStop();
  ASSERT_EQ(2, ReadInputs(TEST_CARRIED_ON_INPUTS, &header, frames, 2));
  ASSERT_EQ(reached, frames[1].ticks);
}

static int NameMissingFolder(const char *, char *path, size_t size) {
  RemoveFileTree("build/no_such_recording");
  snprintf(path, size, "build/no_such_recording");
  return 1;
}

UTEST(replay, a_replay_whose_run_cant_be_recorded_ends_on_the_real_clock) {
  SDL_Scancode held[1] = { SDL_SCANCODE_UNKNOWN };

  Record(RECORDED_LEVEL, held, 1);
  ReplayRecordedFrames(1);
  ReplaySetCarryOnFolder(NameMissingFolder);
  keys[SDL_SCANCODE_A] = 1;
  ReplayUpdate(); /* past the end */
  keys[SDL_SCANCODE_A] = 0;
  ASSERT_FALSE(TimeIsFixed());
}

UTEST(replay, a_carried_on_run_plays_at_normal_speed) {
  SDL_Scancode held[1] = { SDL_SCANCODE_UNKNOWN };

  Record(RECORDED_LEVEL, held, 1);
  ReplayRecordedFrames(1);
  TimeSetSpeed(8);
  ReplayUpdate(); /* past the end */
  ASSERT_EQ(1u, TimeGetSpeed());
  ReplayStop();
}

UTEST(replay, frames_with_nothing_held_before_a_run_is_carried_on_are_recorded) {
  SDL_Scancode held[1] = { SDL_SCANCODE_SPACE };
  replay_header header;
  replay_frame frames[4];

  Record(RECORDED_LEVEL, held, 1);
  ReplayRecordedFrames(1);
  ReplayUpdate(); /* past the end, with nothing held */
  keys[SDL_SCANCODE_A] = 1;
  ReplayUpdate();
  keys[SDL_SCANCODE_A] = 0;
  ReplayStop();
  ASSERT_EQ(3, ReadInputs(TEST_CARRIED_ON_INPUTS, &header, frames, 4));
  ASSERT_EQ(0u, frames[1].held[PAD_PLAYER_ONE]);
}

UTEST(replay, player_two_can_carry_a_run_on) {
  SDL_Scancode held[1] = { SDL_SCANCODE_UNKNOWN };
  replay_header header;
  replay_frame frames[2];

  Record(RECORDED_LEVEL, held, 1);
  ReplayRecordedFrames(1);
  keys[SDL_SCANCODE_KP_0] = 1;
  ReplayUpdate(); /* past the end */
  keys[SDL_SCANCODE_KP_0] = 0;
  ReplayStop();
  ASSERT_EQ(2, ReadInputs(TEST_CARRIED_ON_INPUTS, &header, frames, 2));
  ASSERT_EQ((uint32_t)PAD_CROSS, frames[1].held[PAD_PLAYER_TWO]);
}

UTEST(replay, a_carried_on_frame_is_in_the_file_as_soon_as_its_played) {
  SDL_Scancode held[1] = { SDL_SCANCODE_UNKNOWN };
  replay_header header;
  replay_frame frames[4];

  Record(RECORDED_LEVEL, held, 1);
  ReplayThenPlayLeft(1);
  ReplayUpdate();
  ASSERT_EQ(3, ReadInputs(TEST_CARRIED_ON_INPUTS, &header, frames, 4)); /* before it's closed */
  ReplayStop();
}

UTEST(replay, carrying_a_run_on_leaves_the_replayed_inputs_as_they_were) {
  replay_header before_header, after_header;
  replay_frame before[2], after[2];

  RecordFullFrame();
  ASSERT_EQ(1, ReadTestRecording(&before_header, before, 2));
  ReplayThenPlayLeft(1);
  ReplayStop();
  ASSERT_EQ(1, ReadTestRecording(&after_header, after, 2));
  ASSERT_EQ(0, memcmp(&before[0], &after[0], sizeof(replay_frame)));
}

UTEST(replay, a_carried_on_recording_replays_what_was_played_after) {
  SDL_Scancode held[1] = { SDL_SCANCODE_SPACE };

  Record(RECORDED_LEVEL, held, 1);
  ReplayThenPlayLeft(1);
  ReplayStop();
  ASSERT_EQ(1, ReplayStart(TEST_CARRIED_ON, REPLAY_PLAY, RECORDED_LEVEL, RECORDED_SEED));
  ReplayUpdate();
  ReplayUpdate();
  ASSERT_EQ((uint32_t)PAD_LEFT << 16, SwPadRead(PAD_PLAYER_ONE));
  ReplayStop();
}

UTEST(replay, the_first_frame_after_a_replay_is_recorded_with_a_look_set_as_it_ended) {
  replay_look started_again = { .yaw = 0x456, .pitch = 0 };
  replay_header header;
  replay_frame frames[2];

  RecordFullFrame();
  ReplayRecordedFrames(1);
  ReplaySetLook(started_again);
  keys[SDL_SCANCODE_A] = 1;
  ReplayUpdate(); /* past the end */
  keys[SDL_SCANCODE_A] = 0;
  ReplayStop();
  ASSERT_EQ(2, ReadInputs(TEST_CARRIED_ON_INPUTS, &header, frames, 2));
  ASSERT_EQ(0x456, frames[1].look.yaw);
}

UTEST(replay, watching_a_replay_to_its_end_makes_no_recording) {
  SDL_Scancode held[1] = { SDL_SCANCODE_SPACE };
  replay_header header;
  replay_frame frames[1];

  Record(RECORDED_LEVEL, held, 1);
  ReplayRecordedFrames(1);
  ReplayUpdate(); /* past the end, with nothing held */
  ReplayUpdate();
  ReplayStop();
  ASSERT_EQ(-1, ReadInputs(TEST_CARRIED_ON_INPUTS, &header, frames, 1));
}

UTEST(replay, ending_a_replay_goes_back_to_normal_speed) {
  SDL_Scancode held[1] = { SDL_SCANCODE_UNKNOWN };

  Record(RECORDED_LEVEL, held, 1);
  ASSERT_EQ(1, ReplayStart(TEST_RECORDING, REPLAY_PLAY, RECORDED_LEVEL, RECORDED_SEED));
  TimeSetSpeed(8);
  ReplayUpdate(); /* the only recorded frame */
  ReplayUpdate(); /* past the end */
  ASSERT_EQ(1u, TimeGetSpeed());
}

UTEST(replay, is_playing_only_while_replaying) {
  SDL_Scancode held[1] = { SDL_SCANCODE_UNKNOWN };

  Record(RECORDED_LEVEL, held, 1);
  ASSERT_FALSE(ReplayIsPlaying());
  ASSERT_EQ(1, ReplayStart(TEST_RECORDING, REPLAY_RECORD, RECORDED_LEVEL, RECORDED_SEED));
  ASSERT_FALSE(ReplayIsPlaying()); /* recording isn't replaying */
  ReplayStop();
  ASSERT_EQ(1, ReplayStart(TEST_RECORDING, REPLAY_PLAY, RECORDED_LEVEL, RECORDED_SEED));
  ASSERT_TRUE(ReplayIsPlaying());
  ReplayUpdate(); /* nothing recorded, so this is past the end */
  ASSERT_FALSE(ReplayIsPlaying());
}

UTEST(replay, replay_refuses_a_recording_from_another_boot_level) {
  SDL_Scancode held[1] = { SDL_SCANCODE_UNKNOWN };

  Record(RECORDED_LEVEL, held, 1);
  ASSERT_EQ(0, ReplayStart(TEST_RECORDING, REPLAY_PLAY, OTHER_LEVEL, RECORDED_SEED));
  ASSERT_FALSE(TimeIsFixed());
}

#define OLD_REPLAY_MAGIC 0x32434552 /* "REC2": no look in a frame */

UTEST(replay, a_finished_recording_can_be_played) {
  SDL_Scancode held[1] = { SDL_SCANCODE_UNKNOWN };

  Record(RECORDED_LEVEL, held, 1);
  ASSERT_TRUE(ReplayCanPlay(TEST_RECORDING));
}

UTEST(replay, an_empty_file_cant_be_played) {
  MakeFolder(TEST_RECORDING);
  WriteWholeFile(TEST_RECORDING_INPUTS, "");
  ASSERT_FALSE(ReplayCanPlay(TEST_RECORDING));
}

UTEST(replay, a_recording_in_an_older_format_cant_be_played) {
  replay_header header = { OLD_REPLAY_MAGIC, RECORDED_LEVEL, RECORDED_SEED, 0 };
  FILE *file;

  MakeFolder(TEST_RECORDING);
  file = fopen(TEST_RECORDING_INPUTS, "wb");
  ASSERT_TRUE(file != 0);
  fwrite(&header, sizeof(header), 1, file);
  fclose(file);
  ASSERT_FALSE(ReplayCanPlay(TEST_RECORDING));
}

UTEST(replay, a_missing_recording_cant_be_played) {
  ASSERT_FALSE(ReplayCanPlay("build/no_such_recording"));
}

UTEST(replay, replay_of_a_missing_recording_fails_cleanly) {
  ASSERT_EQ(0, ReplayStart("build/no_such_recording", REPLAY_PLAY, RECORDED_LEVEL, RECORDED_SEED));
  ASSERT_FALSE(TimeIsFixed());
}

#define TEST_REC_DIR "build/test_recorded_inputs"

#define RECORDING_NAMED_FOR_ITS_START "recorded_inputs/2026-10-30_14-05-09"

static void MakeTestRecording(const char *name) {
  char path[256];

  snprintf(path, sizeof(path), "%s/%s", TEST_REC_DIR, name);
  MakeFolder(path);
  snprintf(path, sizeof(path), "%s/%s/inputs", TEST_REC_DIR, name);
  WriteWholeFile(path, "");
}

UTEST(replay, a_recordings_folder_is_named_for_its_start_time) {
  struct tm t = { 0 };
  char name[64];

  t.tm_year = 2026 - 1900; t.tm_mon = 9; t.tm_mday = 30;
  t.tm_hour = 14; t.tm_min = 5; t.tm_sec = 9;
  ReplayFolderName(name, sizeof(name), "recorded_inputs", &t);
  ASSERT_STREQ(RECORDING_NAMED_FOR_ITS_START, name);
}

UTEST(replay, a_recordings_inputs_are_in_its_folder) {
  char path[64];

  ReplayInputsFile(path, sizeof(path), RECORDING_NAMED_FOR_ITS_START);
  ASSERT_STREQ(RECORDING_NAMED_FOR_ITS_START "/inputs", path);
}

UTEST(replay, a_recordings_card_is_in_its_folder) {
  char dir[64];

  ReplayCardDir(dir, sizeof(dir), RECORDING_NAMED_FOR_ITS_START);
  ASSERT_STREQ(RECORDING_NAMED_FOR_ITS_START "/card", dir);
}

UTEST(replay, a_recordings_settings_are_in_its_folder) {
  char path[64];

  ReplaySettingsFile(path, sizeof(path), RECORDING_NAMED_FOR_ITS_START);
  ASSERT_STREQ(RECORDING_NAMED_FOR_ITS_START "/settings.cfg", path);
}

UTEST(replay, a_recordings_version_is_in_its_folder) {
  char path[64];

  ReplayVersionFile(path, sizeof(path), RECORDING_NAMED_FOR_ITS_START);
  ASSERT_STREQ(RECORDING_NAMED_FOR_ITS_START "/version", path);
}

UTEST(replay, recording_into_a_folder_that_isnt_there_fails) {
  RemoveFileTree("build/no_such_recording");
  StartClean();
  ASSERT_EQ(0, ReplayStart("build/no_such_recording", REPLAY_RECORD, RECORDED_LEVEL, RECORDED_SEED));
}

UTEST(replay, the_version_kept_with_a_recording_reads_back) {
  char version[16];

  MakeFolder(TEST_RECORDING);
  ASSERT_TRUE(ReplayKeepVersion(TEST_RECORDING, "1.9"));
  ASSERT_TRUE(ReplayRecordedVersion(TEST_RECORDING, version, sizeof(version)));
  ASSERT_STREQ("1.9", version);
}

UTEST(replay, a_dev_builds_version_is_kept_as_dev) {
  char version[16];

  MakeFolder(TEST_RECORDING);
  ASSERT_TRUE(ReplayKeepVersion(TEST_RECORDING, ""));
  ASSERT_TRUE(ReplayRecordedVersion(TEST_RECORDING, version, sizeof(version)));
  ASSERT_STREQ("dev", version);
}

UTEST(replay, a_version_longer_than_the_buffer_reads_back_cut_to_fit) {
  char version[4];

  MakeFolder(TEST_RECORDING);
  ReplayKeepVersion(TEST_RECORDING, "1.10.2");
  ASSERT_TRUE(ReplayRecordedVersion(TEST_RECORDING, version, sizeof(version)));
  ASSERT_STREQ("1.1", version);
}

UTEST(replay, a_recording_without_a_version_file_has_no_recorded_version) {
  char version[16];

  ASSERT_FALSE(ReplayRecordedVersion("build/no_such_recording", version, sizeof(version)));
}

UTEST(replay, a_release_recordings_label_names_its_version) {
  char label[64];

  MakeFolder(TEST_RECORDING);
  ASSERT_TRUE(ReplayKeepVersion(TEST_RECORDING, "1.9"));
  ReplayVersionLabel(TEST_RECORDING, label, sizeof(label));
  ASSERT_STREQ("recorded on v1.9", label);
}

UTEST(replay, a_dev_build_recordings_label_says_so) {
  char label[64];

  MakeFolder(TEST_RECORDING);
  ASSERT_TRUE(ReplayKeepVersion(TEST_RECORDING, ""));
  ReplayVersionLabel(TEST_RECORDING, label, sizeof(label));
  ASSERT_STREQ("recorded on a dev build", label);
}

UTEST(replay, an_empty_version_file_is_a_dev_builds) {
  char path[64], label[64];

  MakeFolder(TEST_RECORDING);
  ReplayVersionFile(path, sizeof(path), TEST_RECORDING);
  WriteWholeFile(path, "");
  ReplayVersionLabel(TEST_RECORDING, label, sizeof(label));
  ASSERT_STREQ("recorded on a dev build", label);
}

UTEST(replay, the_label_of_a_recording_without_a_version_says_its_from_before_versions) {
  char label[64];

  ReplayVersionLabel("build/no_such_recording", label, sizeof(label));
  ASSERT_STREQ("recorded before v1.9", label);
}

UTEST(replay, a_playing_replay_gives_its_recordings_version_label) {
  StartClean();
  ReplayStart(TEST_RECORDING, REPLAY_RECORD, RECORDED_LEVEL, RECORDED_SEED);
  ReplayUpdate();
  ReplayStop();
  ReplayKeepVersion(TEST_RECORDING, "1.9");
  ASSERT_EQ(1, ReplayStart(TEST_RECORDING, REPLAY_PLAY, RECORDED_LEVEL, RECORDED_SEED));
  ASSERT_STREQ("recorded on v1.9", ReplayPlayingVersionLabel());
  ReplayStop();
}

UTEST(replay, the_newest_recording_has_the_latest_start_time) {
  char path[256];

  RemoveFileTree(TEST_REC_DIR);
  MakeFolder(TEST_REC_DIR);
  MakeTestRecording("2026-10-30_14-05-09");
  MakeTestRecording("2026-11-02_08-00-00");
  MakeTestRecording("2026-10-31_23-59-59");
  ASSERT_EQ(1, ReplayNewestRecording(TEST_REC_DIR, path, sizeof(path)));
  ASSERT_STREQ(TEST_REC_DIR "/2026-11-02_08-00-00", path);
}

UTEST(replay, a_folder_without_inputs_isnt_the_newest_recording) {
  char path[256];

  RemoveFileTree(TEST_REC_DIR);
  MakeFolder(TEST_REC_DIR);
  MakeTestRecording("2026-10-30_14-05-09");
  MakeFolder(TEST_REC_DIR "/_valuable"); /* sorts after every start time */
  ASSERT_EQ(1, ReplayNewestRecording(TEST_REC_DIR, path, sizeof(path)));
  ASSERT_STREQ(TEST_REC_DIR "/2026-10-30_14-05-09", path);
}

UTEST(replay, no_newest_recording_in_an_empty_folder) {
  char path[256];

  RemoveFileTree(TEST_REC_DIR);
  MakeFolder(TEST_REC_DIR);
  ASSERT_EQ(0, ReplayNewestRecording(TEST_REC_DIR, path, sizeof(path)));
}

UTEST(replay, no_newest_recording_in_a_missing_folder) {
  char path[256];

  ASSERT_EQ(0, ReplayNewestRecording("build/no_such_folder", path, sizeof(path)));
}

UTEST(replay, a_loose_inputs_file_is_an_older_recording) {
  RemoveFileTree(TEST_REC_DIR);
  MakeFolder(TEST_REC_DIR);
  WriteWholeFile(TEST_REC_DIR "/2026-10-30_14-05-09.inputs", "");
  ASSERT_TRUE(ReplayHasLooseRecordings(TEST_REC_DIR));
}

UTEST(replay, a_recording_folder_isnt_an_older_recording) {
  RemoveFileTree(TEST_REC_DIR);
  MakeFolder(TEST_REC_DIR);
  MakeTestRecording("2026-10-30_14-05-09");
  ASSERT_FALSE(ReplayHasLooseRecordings(TEST_REC_DIR));
}

UTEST(replay, making_a_folder_that_exists_is_fine) {
  ASSERT_EQ(1, ReplayMakeDir(TEST_REC_DIR));
  ASSERT_EQ(1, ReplayMakeDir(TEST_REC_DIR));
}

UTEST(replay, start_fails_cleanly_for_a_bad_path) {
  ASSERT_EQ(0, ReplayStart("build/no/such/dir/test", REPLAY_RECORD, RECORDED_LEVEL, RECORDED_SEED));
  ASSERT_FALSE(TimeIsFixed());
}
