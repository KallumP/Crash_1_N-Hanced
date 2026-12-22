#include <string.h>
#include <time.h>
#include <utime.h>
#include <sys/stat.h>
#include <unistd.h>
#include "utest.h"
#include "launcher/levels.h"
#include "test_files.h"

#define TEST_LEVELS_REPO "build/test_launcher_levels_repo"
#define TEST_BUILT TEST_LEVELS_REPO "/build/levels"
#define TEST_SOURCES TEST_LEVELS_REPO "/level_src"
#define TEST_NOTE_REPO "build/test_launcher_levels_note"
#define TEST_TITLES_REPO "build/test_launcher_levels_titles"

static void MakeFileSaying(const char *folder, const char *name, const char *text) {
  char path[256];

  snprintf(path, sizeof(path), "%s/%s", folder, name);
  WriteWholeFile(path, text);
}

static void MakeEmptyFile(const char *folder, const char *name) {
  MakeFileSaying(folder, name, "");
}

/* a level source called name in repo's level_src (a folder with a map), its
   folder's path into folder (size long) */
static void MakeSourceIn(const char *repo, const char *name, char *folder, size_t size) {
  snprintf(folder, size, "%s/level_src", repo);
  MakeFolder(repo);
  MakeFolder(folder);
  snprintf(folder, size, "%s/level_src/%s", repo, name);
  MakeFolder(folder);
  MakeEmptyFile(folder, "map.obj");
}

static void MakeLevelsRepo(void) {
  MakeFolder(TEST_LEVELS_REPO);
  MakeFolder(TEST_LEVELS_REPO "/build");
  MakeFolder(TEST_BUILT);
  MakeFolder(TEST_SOURCES);
}

/* a level source's folder in level_src, with a map (a .obj) if with_map */
static void MakeLevelSource(const char *name, int with_map) {
  char folder[256];

  snprintf(folder, sizeof(folder), "%s/%s", TEST_SOURCES, name);
  MakeFolder(folder);
  MakeEmptyFile(folder, "objects.json");
  if (with_map) { MakeEmptyFile(folder, "map.obj"); }
}

static void MakeBuiltLevel(const char *name) {
  char file[128];

  snprintf(file, sizeof(file), "%s.nsd", name);
  MakeEmptyFile(TEST_BUILT, file);
  snprintf(file, sizeof(file), "%s.nsf", name);
  MakeEmptyFile(TEST_BUILT, file);
}

UTEST(launcher_levels, lists_built_levels_in_order_of_title) {
  custom_levels levels;

  MakeFolder("build/test_launcher_levels_built");
  MakeFolder("build/test_launcher_levels_built/build");
  MakeFolder("build/test_launcher_levels_built/build/levels");
  MakeEmptyFile("build/test_launcher_levels_built/build/levels", "tide_ruins.nsd");
  MakeEmptyFile("build/test_launcher_levels_built/build/levels", "mossy_creek.nsd");
  MakeEmptyFile("build/test_launcher_levels_built/build/levels", "notes.txt");
  MakeEmptyFile("build/test_launcher_levels_built/build/levels", "no spaces.nsd");
  ListCustomLevels("build/test_launcher_levels_built", &levels);
  ASSERT_EQ(2, levels.count);
  ASSERT_STREQ("mossy_creek", levels.names[0]);
  ASSERT_TRUE(levels.built[0]);
  ASSERT_STREQ("tide_ruins", levels.names[1]);
}

UTEST(launcher_levels, lists_level_sources_not_yet_built) {
  custom_levels levels;

  MakeLevelsRepo();
  MakeLevelSource("sunset_canyon", 1);
  MakeLevelSource("acid_cave", 1);
  MakeBuiltLevel("acid_cave");
  ListCustomLevels(TEST_LEVELS_REPO, &levels);
  ASSERT_EQ(0, FindCustomLevel(&levels, "acid_cave"));
  ASSERT_TRUE(levels.built[0]);
  ASSERT_EQ(1, FindCustomLevel(&levels, "sunset_canyon"));
  ASSERT_FALSE(levels.built[1]);
}

#define SOURCE_TIME 1000 /* seconds since 1970: the sources were saved, then the level built */
#define BUILT_TIME 2000
#define EDITED_TIME 3000

static void SetFileTime(const char *folder, const char *name, time_t when) {
  char path[256];
  struct utimbuf times = { when, when };

  snprintf(path, sizeof(path), "%s/%s", folder, name);
  utime(path, &times);
}

/* tide_ruins, its sources saved before it was built */
static void MakeBuiltLevelWithSource(void) {
  MakeLevelsRepo();
  MakeLevelSource("tide_ruins", 1);
  MakeBuiltLevel("tide_ruins");
  SetFileTime(TEST_SOURCES "/tide_ruins", "objects.json", SOURCE_TIME);
  SetFileTime(TEST_SOURCES "/tide_ruins", "map.obj", SOURCE_TIME);
  SetFileTime(TEST_BUILT, "tide_ruins.nsd", BUILT_TIME);
}

UTEST(launcher_levels, a_level_built_after_its_sources_is_up_to_date) {
  custom_levels levels;

  MakeBuiltLevelWithSource();
  ListCustomLevels(TEST_LEVELS_REPO, &levels);
  ASSERT_FALSE(levels.out_of_date[FindCustomLevel(&levels, "tide_ruins")]);
}

UTEST(launcher_levels, a_source_saved_after_the_build_makes_it_out_of_date) {
  custom_levels levels;

  MakeBuiltLevelWithSource();
  SetFileTime(TEST_SOURCES "/tide_ruins", "objects.json", EDITED_TIME);
  ListCustomLevels(TEST_LEVELS_REPO, &levels);
  ASSERT_TRUE(levels.out_of_date[FindCustomLevel(&levels, "tide_ruins")]);
}

UTEST(launcher_levels, a_blend_file_saved_after_the_build_doesnt_count) {
  custom_levels levels;

  MakeBuiltLevelWithSource();
  MakeEmptyFile(TEST_SOURCES "/tide_ruins", "tide_ruins.blend");
  SetFileTime(TEST_SOURCES "/tide_ruins", "tide_ruins.blend", EDITED_TIME);
  ListCustomLevels(TEST_LEVELS_REPO, &levels);
  ASSERT_FALSE(levels.out_of_date[FindCustomLevel(&levels, "tide_ruins")]);
}

UTEST(launcher_levels, a_version_file_saved_after_the_build_doesnt_count) {
  custom_levels levels;

  MakeBuiltLevelWithSource();
  MakeEmptyFile(TEST_SOURCES "/tide_ruins", LEVEL_VERSION_FILE);
  SetFileTime(TEST_SOURCES "/tide_ruins", LEVEL_VERSION_FILE, EDITED_TIME);
  ListCustomLevels(TEST_LEVELS_REPO, &levels);
  ASSERT_FALSE(levels.out_of_date[FindCustomLevel(&levels, "tide_ruins")]);
}

UTEST(launcher_levels, an_unbuilt_level_isnt_out_of_date) {
  custom_levels levels;

  MakeLevelsRepo();
  MakeLevelSource("wave_point", 1);
  ListCustomLevels(TEST_LEVELS_REPO, &levels);
  ASSERT_FALSE(levels.out_of_date[FindCustomLevel(&levels, "wave_point")]);
}

UTEST(launcher_levels, a_level_built_and_with_a_source_is_listed_once) {
  custom_levels levels;
  int i, seen = 0;

  MakeLevelsRepo();
  MakeLevelSource("tide_ruins", 1);
  MakeBuiltLevel("tide_ruins");
  ListCustomLevels(TEST_LEVELS_REPO, &levels);
  for (i = 0; i < levels.count; i++) {
    if (strcmp(levels.names[i], "tide_ruins") == 0) { seen++; }
  }
  ASSERT_EQ(1, seen);
}

UTEST(launcher_levels, a_folder_without_a_map_isnt_a_level_source) {
  custom_levels levels;

  MakeLevelsRepo();
  MakeLevelSource("half_made", 0);
  MakeEmptyFile(TEST_SOURCES, "README.md");
  ListCustomLevels(TEST_LEVELS_REPO, &levels);
  ASSERT_EQ(-1, FindCustomLevel(&levels, "half_made"));
  ASSERT_EQ(-1, FindCustomLevel(&levels, "README"));
}

UTEST(launcher_levels, a_source_the_game_cant_boot_isnt_listed) {
  custom_levels levels;

  MakeLevelsRepo();
  MakeLevelSource("has space", 1);
  ListCustomLevels(TEST_LEVELS_REPO, &levels);
  ASSERT_EQ(-1, FindCustomLevel(&levels, "has space"));
}

UTEST(launcher_levels, no_levels_without_the_folders) {
  custom_levels levels;

  ListCustomLevels("build/no_such_repo", &levels);
  ASSERT_EQ(0, levels.count);
}

UTEST(launcher_levels, finds_a_level_by_name) {
  custom_levels levels;

  levels.count = 2;
  strcpy(levels.names[0], "mossy_creek");
  strcpy(levels.names[1], "tide_ruins");
  ASSERT_EQ(1, FindCustomLevel(&levels, "tide_ruins"));
  ASSERT_EQ(-1, FindCustomLevel(&levels, "facing_castle"));
}

/* one level, called tide_ruins, built or not and out of date or not */
static void MakeOneLevel(custom_levels *levels, int built, int out_of_date) {
  levels->count = 1;
  strcpy(levels->names[0], "tide_ruins");
  levels->built[0] = built;
  levels->out_of_date[0] = out_of_date;
}

UTEST(launcher_levels, statuses_say_whether_built_and_up_to_date) {
  custom_levels levels;

  MakeOneLevel(&levels, 0, 0);
  ASSERT_STREQ("not built", CustomLevelStatus(&levels, 0));
  MakeOneLevel(&levels, 1, 0);
  ASSERT_STREQ("built", CustomLevelStatus(&levels, 0));
  MakeOneLevel(&levels, 1, 1);
  ASSERT_STREQ("out of date", CustomLevelStatus(&levels, 0));
}

UTEST(launcher_levels, an_unbuilt_level_is_built) {
  custom_levels levels;

  MakeOneLevel(&levels, 0, 0);
  ASSERT_STREQ("Build", BuildButtonLabel(&levels, 0));
}

UTEST(launcher_levels, a_built_level_is_rebuilt) {
  custom_levels levels;

  MakeOneLevel(&levels, 1, 0);
  ASSERT_STREQ("Rebuild", BuildButtonLabel(&levels, 0));
}

UTEST(launcher_levels, an_out_of_date_level_is_rebuilt) {
  custom_levels levels;

  MakeOneLevel(&levels, 1, 1);
  ASSERT_STREQ("Rebuild", BuildButtonLabel(&levels, 0));
}

/* three levels: two titled Murky Swamp, one Tide Ruins */
static void MakeThreeLevels(custom_levels *levels) {
  levels->count = 3;
  strcpy(levels->names[0], "murky_swamp");
  strcpy(levels->titles[0], "Murky Swamp");
  strcpy(levels->names[1], "murky_swamp_copy");
  strcpy(levels->titles[1], "Murky Swamp");
  strcpy(levels->names[2], "tide_ruins");
  strcpy(levels->titles[2], "Tide Ruins");
}

UTEST(launcher_levels, a_level_titled_as_another_shares_its_title) {
  custom_levels levels;

  MakeThreeLevels(&levels);
  ASSERT_TRUE(SharesTitle(&levels, 0));
  ASSERT_TRUE(SharesTitle(&levels, 1));
}

UTEST(launcher_levels, titles_in_different_capitals_are_shared) {
  custom_levels levels;

  MakeThreeLevels(&levels);
  strcpy(levels.titles[1], "murky SWAMP");
  ASSERT_TRUE(SharesTitle(&levels, 0));
}

UTEST(launcher_levels, a_level_with_its_own_title_shares_none) {
  custom_levels levels;

  MakeThreeLevels(&levels);
  ASSERT_FALSE(SharesTitle(&levels, 2));
}

UTEST(launcher_levels, a_level_not_built_or_out_of_date_is_built_before_its_played) {
  custom_levels levels;

  MakeOneLevel(&levels, 0, 0);
  ASSERT_TRUE(NeedsBuildBeforePlay(&levels, 0));
  MakeOneLevel(&levels, 1, 1);
  ASSERT_TRUE(NeedsBuildBeforePlay(&levels, 0));
}

UTEST(launcher_levels, an_up_to_date_level_is_played_as_it_is) {
  custom_levels levels;

  MakeOneLevel(&levels, 1, 0);
  ASSERT_FALSE(NeedsBuildBeforePlay(&levels, 0));
}

UTEST(launcher_levels, a_built_levels_label_is_its_title) {
  custom_levels levels;
  char label[64];

  levels.count = 1;
  strcpy(levels.names[0], "1_tide_ruins");
  strcpy(levels.titles[0], "Tide Ruins");
  levels.built[0] = 1;
  CustomLevelLabel(&levels, 0, label, sizeof(label));
  ASSERT_STREQ("Tide Ruins", label);
}

UTEST(launcher_levels, an_unbuilt_levels_label_says_so) {
  custom_levels levels;
  char label[64];

  levels.count = 1;
  strcpy(levels.names[0], "3_sunset_canyon");
  strcpy(levels.titles[0], "Sunset Canyon");
  levels.built[0] = 0;
  CustomLevelLabel(&levels, 0, label, sizeof(label));
  ASSERT_STREQ("Sunset Canyon (not built)", label);
}

UTEST(launcher_levels, the_level_sources_folder_opens_as_a_file_url) {
  char url[256];

  LevelSourcesFolderUrl("C:/games/c1x", url, sizeof(url));
  ASSERT_STREQ("file:///C:/games/c1x/level_src", url);
}

/* a level source called name in its own repo, kept apart from the other tests'
   levels, with a .online_level.json saying note */
static void MakeLevelWithNote(const char *name, const char *note) {
  char folder[256];

  MakeSourceIn(TEST_NOTE_REPO, name, folder, sizeof(folder));
  MakeFileSaying(folder, ".online_level.json", note);
}

/* the kind the launcher lists the level source called name as */
static level_kind KindOf(custom_levels *levels, const char *name) {
  ListCustomLevels(TEST_NOTE_REPO, levels);
  return levels->kinds[FindCustomLevel(levels, name)];
}

UTEST(launcher_levels, a_note_without_a_level_id_is_your_own) {
  static custom_levels levels;

  MakeLevelWithNote("broken_note", "{}");
  ASSERT_EQ(LEVEL_OWN, KindOf(&levels, "broken_note"));
}

/* a level source called name in a repo of its own, with level.cfg saying cfg if
   there is one (cfg isn't 0) */
static void MakeTitledLevel(const char *name, const char *cfg) {
  char folder[256];

  MakeSourceIn(TEST_TITLES_REPO, name, folder, sizeof(folder));
  if (cfg) { MakeFileSaying(folder, "level.cfg", cfg); }
}

/* the title the launcher lists the level called name by */
static const char *TitleListed(custom_levels *levels, const char *name) {
  ListCustomLevels(TEST_TITLES_REPO, levels);
  return levels->titles[FindCustomLevel(levels, name)];
}

UTEST(launcher_levels, a_level_source_is_titled_as_its_level_cfg_says) {
  static custom_levels levels;

  MakeTitledLevel("steps", "title = Sunken Steps\n");
  ASSERT_STREQ("Sunken Steps", TitleListed(&levels, "steps"));
}

UTEST(launcher_levels, a_built_level_without_a_source_is_titled_by_its_name) {
  static custom_levels levels;

  MakeTitledLevel("steps", 0);
  MakeFolder(TEST_TITLES_REPO "/build");
  MakeFolder(TEST_TITLES_REPO "/build/levels");
  MakeEmptyFile(TEST_TITLES_REPO "/build/levels", "old_cave.nsd");
  MakeEmptyFile(TEST_TITLES_REPO "/build/levels", "old_cave.nsf");
  ASSERT_STREQ("Old Cave", TitleListed(&levels, "old_cave"));
}

/* what the launcher lists as the version the level called name was made on */
static const char *VersionListed(custom_levels *levels, const char *name) {
  ListCustomLevels(TEST_TITLES_REPO, levels);
  return levels->version_labels[FindCustomLevel(levels, name)];
}

UTEST(launcher_levels, a_level_source_lists_the_version_its_version_file_says) {
  static custom_levels levels;
  char folder[256];

  MakeSourceIn(TEST_TITLES_REPO, "steps", folder, sizeof(folder));
  MakeFileSaying(folder, "c1x_version.json", "{\"version\":\"1.9\"}\n");
  ASSERT_STREQ("v1.9", VersionListed(&levels, "steps"));
}

UTEST(launcher_levels, a_built_level_without_a_source_lists_no_version) {
  static custom_levels levels;

  MakeTitledLevel("steps", 0);
  MakeFolder(TEST_TITLES_REPO "/build");
  MakeFolder(TEST_TITLES_REPO "/build/levels");
  MakeEmptyFile(TEST_TITLES_REPO "/build/levels", "old_cave.nsd");
  MakeEmptyFile(TEST_TITLES_REPO "/build/levels", "old_cave.nsf");
  ASSERT_STREQ("", VersionListed(&levels, "old_cave"));
}

/* repo, kept apart from the other tests', with a level source for each of names
   (ending with 0), titled by its level.cfg as titles says (0 for none), and
   included_levels.txt saying included, if there's one (included isn't 0) */
static void MakeOrderedLevels(const char *repo, const char **names, const char **titles,
  const char *included) {
  char folder[256], cfg[64];
  int i;

  for (i = 0; names[i]; i++) {
    MakeSourceIn(repo, names[i], folder, sizeof(folder));
    if (titles && titles[i]) {
      snprintf(cfg, sizeof(cfg), "title = %s\n", titles[i]);
      MakeFileSaying(folder, "level.cfg", cfg);
    }
  }
  snprintf(folder, sizeof(folder), "%s/level_src", repo);
  if (included) { MakeFileSaying(folder, "included_levels.txt", included); }
}

UTEST(launcher_levels, included_levels_come_first_in_their_order) {
  static custom_levels levels;
  const char *names[] = { "aardvark", "1_tide_ruins", "2_mossy_creek", 0 };

  MakeOrderedLevels("build/test_launcher_levels_included", names, 0,
    "# comes with c1x\n2_mossy_creek\n1_tide_ruins\n");
  ListCustomLevels("build/test_launcher_levels_included", &levels);
  ASSERT_STREQ("2_mossy_creek", levels.names[0]);
  ASSERT_STREQ("1_tide_ruins", levels.names[1]);
  ASSERT_STREQ("aardvark", levels.names[2]);
}

UTEST(launcher_levels, levels_not_included_are_in_order_of_their_titles) {
  static custom_levels levels;
  const char *names[] = { "beta", "zeta_cave", 0 };
  const char *titles[] = { 0, "Alpha", 0 };

  MakeOrderedLevels("build/test_launcher_levels_by_title", names, titles, 0);
  ListCustomLevels("build/test_launcher_levels_by_title", &levels);
  ASSERT_STREQ("zeta_cave", levels.names[0]);
  ASSERT_STREQ("beta", levels.names[1]);
}

/* repo's level source called name, downloaded: it notes its online level */
static void NoteDownloaded(const char *repo, const char *name, int id) {
  char folder[256], note[64];

  snprintf(folder, sizeof(folder), "%s/level_src/%s", repo, name);
  snprintf(note, sizeof(note), "{\"levelId\":%d,\"version\":1}", id);
  MakeFileSaying(folder, ".online_level.json", note);
}

#define TEST_KINDS_REPO "build/test_launcher_levels_kinds"
#define ZZ_DOWNLOAD_ID 42 /* two digits, so it takes the whole id to find it */

/* the levels in TEST_KINDS_REPO: 1_tide_ruins comes with c1x, zz_download was
   downloaded, and aardvark is the player's own */
static void ListLevelsOfEachKind(custom_levels *levels) {
  const char *names[] = { "aardvark", "zz_download", "1_tide_ruins", 0 };

  MakeOrderedLevels(TEST_KINDS_REPO, names, 0, "1_tide_ruins\n");
  NoteDownloaded(TEST_KINDS_REPO, "zz_download", ZZ_DOWNLOAD_ID);
  ListCustomLevels(TEST_KINDS_REPO, levels);
}

UTEST(launcher_levels, an_included_level_comes_with_c1x) {
  static custom_levels levels;

  ListLevelsOfEachKind(&levels);
  ASSERT_EQ(LEVEL_COMES_WITH_C1X, levels.kinds[FindCustomLevel(&levels, "1_tide_ruins")]);
}

UTEST(launcher_levels, a_level_that_comes_with_c1x_lists_its_version) {
  static custom_levels levels;

  ListLevelsOfEachKind(&levels);
  MakeFileSaying(TEST_KINDS_REPO "/level_src/1_tide_ruins", LEVEL_VERSION_FILE,
    "{\"version\":\"1.0\"}\n");
  ListCustomLevels(TEST_KINDS_REPO, &levels);
  ASSERT_STREQ("v1.0", levels.version_labels[FindCustomLevel(&levels, "1_tide_ruins")]);
}

UTEST(launcher_levels, a_level_noting_its_online_level_was_downloaded) {
  static custom_levels levels;

  ListLevelsOfEachKind(&levels);
  ASSERT_EQ(LEVEL_DOWNLOADED, levels.kinds[FindCustomLevel(&levels, "zz_download")]);
}

UTEST(launcher_levels, a_downloaded_level_is_found_by_its_online_id) {
  static custom_levels levels;

  ListLevelsOfEachKind(&levels);
  ASSERT_EQ(FindCustomLevel(&levels, "zz_download"), FindDownloadedLevel(&levels, ZZ_DOWNLOAD_ID));
}

UTEST(launcher_levels, no_level_is_found_for_an_online_level_you_dont_have) {
  static custom_levels levels;

  ListLevelsOfEachKind(&levels);
  ASSERT_EQ(-1, FindDownloadedLevel(&levels, ZZ_DOWNLOAD_ID + 1));
}

UTEST(launcher_levels, no_level_is_found_for_online_id_0) {
  static custom_levels levels;

  ListLevelsOfEachKind(&levels);
  ASSERT_EQ(-1, FindDownloadedLevel(&levels, 0));
}

UTEST(launcher_levels, your_own_level_is_found_by_its_folder) {
  static custom_levels levels;

  ListLevelsOfEachKind(&levels);
  ASSERT_TRUE(IsOwnLevel(&levels, "aardvark"));
}

UTEST(launcher_levels, a_downloaded_level_isnt_your_own) {
  static custom_levels levels;

  ListLevelsOfEachKind(&levels);
  ASSERT_FALSE(IsOwnLevel(&levels, "zz_download"));
}

UTEST(launcher_levels, a_level_that_comes_with_c1x_isnt_your_own) {
  static custom_levels levels;

  ListLevelsOfEachKind(&levels);
  ASSERT_FALSE(IsOwnLevel(&levels, "1_tide_ruins"));
}

UTEST(launcher_levels, a_folder_with_no_level_isnt_your_own) {
  static custom_levels levels;

  ListLevelsOfEachKind(&levels);
  ASSERT_FALSE(IsOwnLevel(&levels, "no_such_level"));
}

#define TEST_OWN_REPO "build/test_launcher_levels_own"

/* a level built from a source still in level_src, and one whose source is gone */
static void ListOwnBuiltLevels(custom_levels *levels) {
  const char *names[] = { "with_source", 0 };

  MakeOrderedLevels(TEST_OWN_REPO, names, 0, 0);
  MakeFolder(TEST_OWN_REPO "/build");
  MakeFolder(TEST_OWN_REPO "/build/levels");
  MakeEmptyFile(TEST_OWN_REPO "/build/levels", "with_source.nsd");
  MakeEmptyFile(TEST_OWN_REPO "/build/levels", "only_built.nsd");
  ListCustomLevels(TEST_OWN_REPO, levels);
}

UTEST(launcher_levels, a_level_only_built_isnt_your_own) {
  static custom_levels levels;

  ListOwnBuiltLevels(&levels);
  ASSERT_FALSE(IsOwnLevel(&levels, "only_built"));
}

UTEST(launcher_levels, a_built_level_with_its_source_is_your_own) {
  static custom_levels levels;

  ListOwnBuiltLevels(&levels);
  ASSERT_TRUE(IsOwnLevel(&levels, "with_source"));
}

UTEST(launcher_levels, no_folder_isnt_your_own) {
  static custom_levels levels;

  ListLevelsOfEachKind(&levels);
  ASSERT_FALSE(IsOwnLevel(&levels, ""));
}

#define TEST_SORTED_IDS_REPO "build/test_launcher_levels_sorted_ids"

/* two downloaded levels, a_level titled Zebra and b_level titled Apple, so
   listing them by title turns their folders' order round */
static void ListTwoDownloadedLevels(custom_levels *levels) {
  const char *names[] = { "a_level", "b_level", 0 };
  const char *titles[] = { "Zebra", "Apple", 0 };

  MakeOrderedLevels(TEST_SORTED_IDS_REPO, names, titles, 0);
  NoteDownloaded(TEST_SORTED_IDS_REPO, "a_level", 7);
  NoteDownloaded(TEST_SORTED_IDS_REPO, "b_level", 9);
  ListCustomLevels(TEST_SORTED_IDS_REPO, levels);
}

UTEST(launcher_levels, downloaded_levels_keep_their_own_online_ids_once_listed) {
  static custom_levels levels;

  ListTwoDownloadedLevels(&levels);
  ASSERT_EQ(FindCustomLevel(&levels, "a_level"), FindDownloadedLevel(&levels, 7));
}

UTEST(launcher_levels, any_other_level_is_the_players_own) {
  static custom_levels levels;

  ListLevelsOfEachKind(&levels);
  ASSERT_EQ(LEVEL_OWN, levels.kinds[FindCustomLevel(&levels, "aardvark")]);
}

UTEST(launcher_levels, downloaded_levels_come_after_those_with_c1x_and_before_your_own) {
  static custom_levels levels;

  ListLevelsOfEachKind(&levels);
  ASSERT_STREQ("1_tide_ruins", levels.names[0]);
  ASSERT_STREQ("zz_download", levels.names[1]);
  ASSERT_STREQ("aardvark", levels.names[2]);
}

UTEST(launcher_levels, the_first_level_of_a_kind_starts_its_section) {
  static custom_levels levels;

  ListLevelsOfEachKind(&levels);
  ASSERT_TRUE(StartsLevelKind(&levels, FindCustomLevel(&levels, "zz_download")));
}

UTEST(launcher_levels, a_level_after_one_of_its_kind_doesnt_start_a_section) {
  static custom_levels levels;
  const char *names[] = { "aardvark", "beaver", 0 };

  MakeOrderedLevels("build/test_launcher_levels_one_kind", names, 0, 0);
  ListCustomLevels("build/test_launcher_levels_one_kind", &levels);
  ASSERT_FALSE(StartsLevelKind(&levels, 1));
}

UTEST(launcher_levels, titles_are_in_order_whatever_their_capitals) {
  static custom_levels levels;
  const char *names[] = { "first", "second", 0 };
  const char *titles[] = { "apple", "Banana", 0 };

  MakeOrderedLevels("build/test_launcher_levels_capitals", names, titles, 0);
  ListCustomLevels("build/test_launcher_levels_capitals", &levels);
  ASSERT_STREQ("first", levels.names[0]);
}

UTEST(launcher_levels, levels_with_the_same_title_are_in_order_of_folder) {
  static custom_levels levels;
  const char *names[] = { "z_level", "a_level", 0 };
  const char *titles[] = { "Same", "Same", 0 };

  MakeOrderedLevels("build/test_launcher_levels_same_title", names, titles, 0);
  ListCustomLevels("build/test_launcher_levels_same_title", &levels);
  ASSERT_STREQ("a_level", levels.names[0]);
}

UTEST(launcher_levels, the_included_list_can_have_blank_lines_and_windows_line_ends) {
  static custom_levels levels;
  const char *names[] = { "1_tide_ruins", "2_mossy_creek", 0 };

  MakeOrderedLevels("build/test_launcher_levels_crlf", names, 0,
    "\r\n2_mossy_creek\r\n\r\n1_tide_ruins\r\n");
  ListCustomLevels("build/test_launcher_levels_crlf", &levels);
  ASSERT_STREQ("2_mossy_creek", levels.names[0]);
  ASSERT_STREQ("1_tide_ruins", levels.names[1]);
}

UTEST(launcher_levels, an_included_level_that_was_downloaded_comes_with_c1x) {
  static custom_levels levels;
  const char *names[] = { "1_tide_ruins", 0 };

  MakeOrderedLevels("build/test_launcher_levels_both", names, 0, "1_tide_ruins\n");
  NoteDownloaded("build/test_launcher_levels_both", "1_tide_ruins", 1);
  ListCustomLevels("build/test_launcher_levels_both", &levels);
  ASSERT_EQ(LEVEL_COMES_WITH_C1X, levels.kinds[0]);
}

#define TEST_DELETE_REPO "build/test_launcher_levels_delete"

static int IsThere(const char *path) {
  struct stat info;

  return stat(path, &info) == 0;
}

/* a built level source called name in TEST_DELETE_REPO, with a folder inside its own */
static void MakeLevelToDelete(const char *name) {
  char folder[256], textures[256], built[256];

  MakeSourceIn(TEST_DELETE_REPO, name, folder, sizeof(folder));
  snprintf(textures, sizeof(textures), "%s/textures", folder);
  MakeFolder(textures);
  MakeEmptyFile(textures, "floor.png");
  MakeFolder(TEST_DELETE_REPO "/build");
  MakeFolder(TEST_DELETE_REPO "/build/levels");
  snprintf(built, sizeof(built), "%s.nsd", name);
  MakeEmptyFile(TEST_DELETE_REPO "/build/levels", built);
  snprintf(built, sizeof(built), "%s.nsf", name);
  MakeEmptyFile(TEST_DELETE_REPO "/build/levels", built);
}

UTEST(launcher_levels, deleting_a_level_removes_its_source_and_its_build) {
  MakeLevelToDelete("gone");
  ASSERT_TRUE(DeleteCustomLevel(TEST_DELETE_REPO, "gone"));
  ASSERT_FALSE(IsThere(TEST_DELETE_REPO "/level_src/gone"));
  ASSERT_FALSE(IsThere(TEST_DELETE_REPO "/build/levels/gone.nsd"));
  ASSERT_FALSE(IsThere(TEST_DELETE_REPO "/build/levels/gone.nsf"));
}

UTEST(launcher_levels, deleting_a_level_leaves_the_others) {
  MakeLevelToDelete("gone");
  MakeLevelToDelete("kept");
  DeleteCustomLevel(TEST_DELETE_REPO, "gone");
  ASSERT_TRUE(IsThere(TEST_DELETE_REPO "/level_src/kept/textures/floor.png"));
  ASSERT_TRUE(IsThere(TEST_DELETE_REPO "/build/levels/kept.nsf"));
}

UTEST(launcher_levels, deleting_a_level_removes_its_song_and_its_volume) {
  MakeLevelToDelete("gone");
  MakeEmptyFile(TEST_DELETE_REPO "/build/levels", "gone.ogg");
  MakeEmptyFile(TEST_DELETE_REPO "/build/levels", "gone.volume");
  DeleteCustomLevel(TEST_DELETE_REPO, "gone");
  ASSERT_FALSE(IsThere(TEST_DELETE_REPO "/build/levels/gone.ogg"));
  ASSERT_FALSE(IsThere(TEST_DELETE_REPO "/build/levels/gone.volume"));
}

UTEST(launcher_levels, deleting_a_level_leaves_one_whose_name_starts_the_same) {
  MakeLevelToDelete("gone");
  MakeLevelToDelete("gone_too");
  DeleteCustomLevel(TEST_DELETE_REPO, "gone");
  ASSERT_TRUE(IsThere(TEST_DELETE_REPO "/build/levels/gone_too.nsf"));
}

UTEST(launcher_levels, a_built_level_with_no_source_is_deleted) {
  MakeFolder(TEST_DELETE_REPO);
  MakeFolder(TEST_DELETE_REPO "/build");
  MakeFolder(TEST_DELETE_REPO "/build/levels");
  MakeEmptyFile(TEST_DELETE_REPO "/build/levels", "sourceless.nsf");
  ASSERT_TRUE(DeleteCustomLevel(TEST_DELETE_REPO, "sourceless"));
}

UTEST(launcher_levels, a_source_never_built_is_deleted) {
  char folder[256];

  MakeSourceIn(TEST_DELETE_REPO, "unbuilt", folder, sizeof(folder));
  ASSERT_TRUE(DeleteCustomLevel(TEST_DELETE_REPO, "unbuilt"));
}

UTEST(launcher_levels, a_level_with_no_name_isnt_deleted) {
  MakeLevelToDelete("kept");
  ASSERT_FALSE(DeleteCustomLevel(TEST_DELETE_REPO, ""));
  ASSERT_TRUE(IsThere(TEST_DELETE_REPO "/level_src/kept/map.obj"));
}

UTEST(launcher_levels, a_name_reaching_out_of_level_src_isnt_deleted) {
  MakeFolder(TEST_DELETE_REPO "/outside");
  MakeEmptyFile(TEST_DELETE_REPO "/outside", "keep.txt");
  ASSERT_FALSE(DeleteCustomLevel(TEST_DELETE_REPO, "../outside"));
  ASSERT_TRUE(IsThere(TEST_DELETE_REPO "/outside/keep.txt"));
}

#ifndef _WIN32
/* gone's textures folder can't have its files removed until UnlockTextures */
static void LockTextures(void) {
  chmod(TEST_DELETE_REPO "/level_src/gone/textures", 0500);
}

static void UnlockTextures(void) {
  chmod(TEST_DELETE_REPO "/level_src/gone/textures", 0700);
}

/* gone's folder holds a link to the folder "linked", outside level_src */
static void LinkOutOfGone(void) {
  MakeFolder(TEST_DELETE_REPO "/linked");
  MakeEmptyFile(TEST_DELETE_REPO "/linked", "keep.txt");
  symlink("../../linked", TEST_DELETE_REPO "/level_src/gone/link");
}

UTEST(launcher_levels, deleting_a_level_leaves_what_a_link_in_it_points_to) {
  MakeLevelToDelete("gone");
  LinkOutOfGone();
  DeleteCustomLevel(TEST_DELETE_REPO, "gone");
  ASSERT_TRUE(IsThere(TEST_DELETE_REPO "/linked/keep.txt"));
}

UTEST(launcher_levels, a_level_whose_source_cant_all_be_removed_keeps_its_build) {
  MakeLevelToDelete("gone");
  LockTextures();
  DeleteCustomLevel(TEST_DELETE_REPO, "gone");
  UnlockTextures();
  ASSERT_TRUE(IsThere(TEST_DELETE_REPO "/build/levels/gone.nsf"));
}

UTEST(launcher_levels, a_level_whose_source_cant_all_be_removed_isnt_deleted) {
  MakeLevelToDelete("gone");
  LockTextures();
  ASSERT_FALSE(DeleteCustomLevel(TEST_DELETE_REPO, "gone"));
  UnlockTextures();
}
#endif
