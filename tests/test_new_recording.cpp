#include <string.h>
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
