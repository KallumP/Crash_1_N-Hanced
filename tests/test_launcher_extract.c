#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <SDL2/SDL.h>
#include "utest.h"
#include "launcher/extract.h"
#include "launcher/extraction.h"
#include "test_disc.h"

#define TEST_EXTRACT_DISC "build/test_extract_disc.iso"
#define TEST_EXTRACT_OUT "build/test_extract_streams"

/* the bytes of a file, how many in length; 0 if it isn't there */
static int ReadTestFile(const char *path, unsigned char *data, int max, int *length) {
  FILE *file = fopen(path, "rb");

  if (!file) { return 0; }
  *length = fread(data, 1, max, file);
  fclose(file);
  return 1;
}

static void RemoveExtractedFilesIn(const char *folder) {
  char path[256];

  snprintf(path, sizeof(path), "%s/s0000009.nsd", folder);
  remove(path);
  snprintf(path, sizeof(path), "%s/s0000009.nsf", folder);
  remove(path);
  snprintf(path, sizeof(path), "%s/readme.txt", folder);
  remove(path);
  rmdir(folder);
}

static void RemoveExtractedFiles(void) {
  RemoveExtractedFilesIn(TEST_EXTRACT_OUT "/crash2");
  RemoveExtractedFilesIn(TEST_EXTRACT_OUT "/crash3");
  RemoveExtractedFilesIn(TEST_EXTRACT_OUT);
}

static int ExtractTestDisc(const test_disc *disc, int game, char *message, size_t size) {
  RemoveExtractedFiles();
  WriteTestIso(disc, TEST_EXTRACT_DISC);
  return ExtractStreams(TEST_EXTRACT_DISC, TEST_EXTRACT_OUT, game, message, size);
}

UTEST(launcher_extract, copies_the_stream_files_in_lower_case) {
  test_disc disc;
  char message[256];
  unsigned char data[4096];
  int length;

  MakeTestDisc(&disc);
  ASSERT_EQ(2, ExtractTestDisc(&disc, 1, message, sizeof(message)));
  ASSERT_TRUE(ReadTestFile(TEST_EXTRACT_OUT "/s0000009.nsd", data, sizeof(data), &length));
  ASSERT_EQ(5, length);
  ASSERT_EQ(0, memcmp("nsd!!", data, 5));
  ASSERT_TRUE(ReadTestFile(TEST_EXTRACT_OUT "/s0000009.nsf", data, sizeof(data), &length));
  ASSERT_EQ(TEST_DISC_SECTOR + 3, length);
  ASSERT_EQ(0xaa, data[0]);
  ASSERT_EQ(0xbb, data[TEST_DISC_SECTOR + 2]);
  ASSERT_FALSE(ReadTestFile(TEST_EXTRACT_OUT "/readme.txt", data, sizeof(data), &length));
  ASSERT_STREQ("Extracted 2 files to " TEST_EXTRACT_OUT ".", message);
}

UTEST(launcher_extract, reads_a_raw_bin) {
  test_disc disc;
  char message[256];

  MakeTestDisc(&disc);
  RemoveExtractedFiles();
  WriteTestBin(&disc, TEST_EXTRACT_DISC);
  ASSERT_EQ(2, ExtractStreams(TEST_EXTRACT_DISC, TEST_EXTRACT_OUT, 1, message, sizeof(message)));
}

UTEST(launcher_extract, something_that_isnt_a_disc_image_is_an_error) {
  test_disc disc;
  char message[256];

  memset(&disc, 0, sizeof(disc));
  disc.count = TEST_DISC_SECTORS;
  ASSERT_EQ(-1, ExtractTestDisc(&disc, 1, message, sizeof(message)));
  ASSERT_TRUE(strstr(message, "not a recognised disc image") != 0);
}

UTEST(launcher_extract, a_disc_image_that_ends_early_is_an_error) {
  test_disc disc;
  char message[256];

  MakeTestDisc(&disc);
  disc.count = 21;
  ASSERT_EQ(-1, ExtractTestDisc(&disc, 1, message, sizeof(message)));
  ASSERT_TRUE(strstr(message, "ends early") != 0);
}

UTEST(launcher_extract, a_missing_disc_image_is_an_error) {
  char message[256];

  ASSERT_EQ(-1, ExtractStreams("build/no_such_disc.iso", TEST_EXTRACT_OUT, 1, message, sizeof(message)));
  ASSERT_TRUE(strstr(message, "Couldn't open") != 0);
}

UTEST(launcher_extract, a_disc_without_the_games_files_is_an_error_and_writes_nothing) {
  test_disc disc;
  char message[256];
  unsigned char data[16];
  int length;

  MakeTestDisc(&disc);
  RemoveStreamFolder(&disc);
  ASSERT_EQ(-1, ExtractTestDisc(&disc, 1, message, sizeof(message)));
  ASSERT_TRUE(strstr(message, ".NSD/.NSF files found") != 0);
  ASSERT_FALSE(ReadTestFile(TEST_EXTRACT_OUT "/s0000009.nsd", data, sizeof(data), &length));
}

static int Extracted(const char *path) {
  unsigned char data[16];
  int length;

  return ReadTestFile(path, data, sizeof(data), &length);
}

static int ExtractGameDisc(const char *exe, int game, char *message, size_t size) {
  test_disc disc;

  MakeTestDisc(&disc);
  SetTestDiscGame(&disc, exe);
  return ExtractTestDisc(&disc, game, message, size);
}

UTEST(launcher_extract, a_crash_2_discs_files_go_in_their_own_folder) {
  char message[256];

  ASSERT_EQ(2, ExtractGameDisc("SCUS_941.54", 2, message, sizeof(message)));
  ASSERT_TRUE(Extracted(TEST_EXTRACT_OUT "/crash2/s0000009.nsd"));
  ASSERT_TRUE(Extracted(TEST_EXTRACT_OUT "/crash2/s0000009.nsf"));
  ASSERT_FALSE(Extracted(TEST_EXTRACT_OUT "/s0000009.nsd"));
}

UTEST(launcher_extract, a_crash_3_discs_files_go_in_their_own_folder) {
  char message[256];

  ASSERT_EQ(2, ExtractGameDisc("SCUS_942.44", 3, message, sizeof(message)));
  ASSERT_TRUE(Extracted(TEST_EXTRACT_OUT "/crash3/s0000009.nsd"));
  ASSERT_FALSE(Extracted(TEST_EXTRACT_OUT "/s0000009.nsd"));
}

UTEST(launcher_extract, a_crash_2_disc_says_which_game_it_was) {
  char message[256];

  ExtractGameDisc("SCUS_941.54", 2, message, sizeof(message));
  ASSERT_STREQ("Extracted 2 Crash 2 files to " TEST_EXTRACT_OUT "/crash2.", message);
}

UTEST(launcher_extract, a_european_crash_3_disc_isnt_extracted) {
  char message[256];

  ASSERT_EQ(-1, ExtractGameDisc("SCES_014.20", 3, message, sizeof(message)));
  ASSERT_FALSE(Extracted(TEST_EXTRACT_OUT "/crash3/s0000009.nsd"));
}

UTEST(launcher_extract, a_japanese_crash_3_disc_isnt_extracted) {
  char message[256];

  ASSERT_EQ(-1, ExtractGameDisc("SCPS_100.73", 3, message, sizeof(message)));
  ASSERT_FALSE(Extracted(TEST_EXTRACT_OUT "/crash3/s0000009.nsd"));
}

UTEST(launcher_extract, a_crash_3_disc_not_of_the_usa_version_says_its_needed) {
  char message[256];

  ExtractGameDisc("SCES_014.20", 3, message, sizeof(message));
  ASSERT_STREQ("This is Crash 3's European or Japanese version; choose its USA version.", message);
}

UTEST(launcher_extract, a_european_crash_2_disc_isnt_extracted) {
  char message[256];

  ASSERT_EQ(-1, ExtractGameDisc("SCES_009.67", 2, message, sizeof(message)));
}

UTEST(launcher_extract, a_system_cnf_longer_than_is_read_is_read_as_far_as_that) {
  test_disc disc;
  char message[256];

  MakeTestDisc(&disc);
  SetTestDiscGame(&disc, "SCUS_942.44");
  SetTestDiscCnfSize(&disc, 4000);
  ASSERT_EQ(2, ExtractTestDisc(&disc, 3, message, sizeof(message)));
}

UTEST(launcher_extract, a_folder_named_system_cnf_isnt_read_as_it) {
  test_disc disc;
  char message[256];

  MakeTestDisc(&disc);
  SetTestDiscGame(&disc, "SCUS_942.44");
  MakeTestDiscCnfAFolder(&disc);
  ASSERT_EQ(2, ExtractTestDisc(&disc, 1, message, sizeof(message)));
}

UTEST(launcher_extract, a_crash_1_disc_chosen_for_crash_3_isnt_extracted) {
  char message[256];

  ASSERT_EQ(-1, ExtractGameDisc("SCUS_949.00", 3, message, sizeof(message)));
  ASSERT_FALSE(Extracted(TEST_EXTRACT_OUT "/s0000009.nsd"));
}

UTEST(launcher_extract, a_crash_3_disc_chosen_for_crash_1_isnt_extracted) {
  char message[256];

  ASSERT_EQ(-1, ExtractGameDisc("SCUS_942.44", 1, message, sizeof(message)));
  ASSERT_FALSE(Extracted(TEST_EXTRACT_OUT "/crash3/s0000009.nsd"));
}

UTEST(launcher_extract, a_disc_of_another_game_says_which_game_it_is) {
  char message[256];

  ExtractGameDisc("SCUS_949.00", 3, message, sizeof(message));
  ASSERT_STREQ("This is Crash 1's disc; choose Crash 3's USA version.", message);
}

UTEST(launcher_extract, a_crash_1_discs_files_go_in_streams) {
  char message[256];

  ASSERT_EQ(2, ExtractGameDisc("SCUS_949.00", 1, message, sizeof(message)));
  ASSERT_TRUE(Extracted(TEST_EXTRACT_OUT "/s0000009.nsd"));
  ASSERT_STREQ("Extracted 2 files to " TEST_EXTRACT_OUT ".", message);
}

/* waits for the extraction to finish, up to 5 seconds; whether it did */
static int WaitForExtraction(extraction *job) {
  int waited;

  for (waited = 0; waited < 5000; waited += 10) {
    if (UpdateExtraction(job)) { return 1; }
    SDL_Delay(10);
  }
  return 0;
}

UTEST(launcher_extraction, extracts_in_the_background) {
  test_disc disc;
  extraction job = {0};

  MakeTestDisc(&disc);
  RemoveExtractedFiles();
  WriteTestIso(&disc, TEST_EXTRACT_DISC);
  ASSERT_TRUE(StartExtraction(&job, TEST_EXTRACT_DISC, TEST_EXTRACT_OUT, 1));
  ASSERT_TRUE(IsExtractionRunning(&job));
  ASSERT_TRUE(WaitForExtraction(&job));
  ASSERT_FALSE(IsExtractionRunning(&job));
  ASSERT_EQ(2, job.file_count);
  ASSERT_STREQ("Extracted 2 files to " TEST_EXTRACT_OUT ".", job.message);
}

UTEST(launcher_extraction, says_why_it_failed) {
  extraction job = {0};

  ASSERT_TRUE(StartExtraction(&job, "build/no_such_disc.iso", TEST_EXTRACT_OUT, 1));
  ASSERT_TRUE(WaitForExtraction(&job));
  ASSERT_EQ(-1, job.file_count);
  ASSERT_TRUE(strstr(job.message, "Couldn't open") != 0);
}

UTEST(launcher_extraction, finishing_is_reported_once) {
  extraction job = {0};

  ASSERT_TRUE(StartExtraction(&job, "build/no_such_disc.iso", TEST_EXTRACT_OUT, 1));
  ASSERT_TRUE(WaitForExtraction(&job));
  ASSERT_FALSE(UpdateExtraction(&job));
}

UTEST(launcher_extraction, nothing_runs_before_starting) {
  extraction job = {0};

  ASSERT_FALSE(IsExtractionRunning(&job));
  ASSERT_FALSE(UpdateExtraction(&job));
}