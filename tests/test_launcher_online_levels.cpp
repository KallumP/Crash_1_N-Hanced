#include <string.h>
#include "utest.h"
#include "launcher/online_levels.h"
#include "test_tools_command.h"

UTEST(launcher_online_levels, the_top_levels_list_runs_from_the_tools) {
  char command[512];

  ASSERT_TRUE(ListOnlineLevelsCommand(REPO, "", command, sizeof(command)));
  ASSERT_STREQ(TOOLS " list-online-levels", command);
}

UTEST(launcher_online_levels, a_search_lists_the_levels_with_its_name) {
  char command[512];

  ASSERT_TRUE(ListOnlineLevelsCommand(REPO, "tide ruins-2_b", command, sizeof(command)));
  ASSERT_STREQ(TOOLS " list-online-levels tide ruins-2_b", command);
}

UTEST(launcher_online_levels, a_search_with_other_characters_runs_nothing) {
  char command[512];

  ASSERT_FALSE(ListOnlineLevelsCommand(REPO, "tide & calc", command, sizeof(command)));
}

UTEST(launcher_online_levels, a_search_too_long_to_keep_runs_nothing) {
  char command[512], name[ONLINE_SEARCH_MAX + 1];

  memset(name, 'a', ONLINE_SEARCH_MAX);
  name[ONLINE_SEARCH_MAX] = 0;
  ASSERT_FALSE(ListOnlineLevelsCommand(REPO, name, command, sizeof(command)));
}

UTEST(launcher_online_levels, a_search_is_trimmed_with_one_space_between_words) {
  char tidy[ONLINE_SEARCH_MAX];

  TidySearch("  tide   ruins ", tidy, sizeof(tidy));
  ASSERT_STREQ("tide ruins", tidy);
}

UTEST(launcher_online_levels, a_search_of_only_spaces_is_no_search) {
  char tidy[ONLINE_SEARCH_MAX];

  TidySearch("   ", tidy, sizeof(tidy));
  ASSERT_STREQ("", tidy);
}

UTEST(launcher_online_levels, a_search_has_letters_numbers_spaces_dashes_underscores) {
  const char *allowed;

  for (allowed = "aZ7 -_"; *allowed; allowed++) {
    ASSERT_TRUE(IsSearchCharacter(*allowed));
  }
}

UTEST(launcher_online_levels, a_search_has_nothing_past_ascii) {
  /* a chinese character, which can be typed in the box */
  ASSERT_FALSE(IsSearchCharacter(0x4E2D));
}

UTEST(launcher_online_levels, a_search_has_nothing_a_shell_or_the_level_server_reads) {
  const char *refused;

  for (refused = "&\"'*%|;"; *refused; refused++) {
    ASSERT_FALSE(IsSearchCharacter(*refused));
  }
}

UTEST(launcher_online_levels, a_download_runs_from_the_tools_with_the_levels_id) {
  char command[512];

  ASSERT_TRUE(DownloadLevelCommand(REPO, 17302, command, sizeof(command)));
  ASSERT_STREQ(TOOLS " download-level 17302", command);
}

UTEST(launcher_online_levels, a_line_is_a_levels_id_author_name_downloads_and_update_day) {
  online_levels levels;

  FindOnlineLevels("online level: 17302\tkallum\tTide Ruins\t42\t2026-12-09\t1.9\n", &levels);
  ASSERT_EQ(1, levels.count);
  ASSERT_EQ(17302, levels.ids[0]);
  ASSERT_STREQ("kallum", levels.authors[0]);
  ASSERT_STREQ("Tide Ruins", levels.names[0]);
  ASSERT_EQ(42, levels.downloads[0]);
  ASSERT_STREQ("2026-12-09", levels.updated[0]);
}

/* static, so the label it gives back outlives the call */
static const char *VersionLabelOfLineEndingIn(const char *ending) {
  static online_levels levels;
  char line[256];

  snprintf(line, sizeof(line), "online level: 1\ta\tOne\t0\t2026-12-09%s\n", ending);
  FindOnlineLevels(line, &levels);
  return levels.version_labels[0];
}

UTEST(launcher_online_levels, a_line_says_the_release_its_level_was_made_on) {
  ASSERT_STREQ("v1.9", VersionLabelOfLineEndingIn("\t1.9"));
}

UTEST(launcher_online_levels, a_line_says_its_level_was_made_on_a_dev_build) {
  ASSERT_STREQ("dev build", VersionLabelOfLineEndingIn("\tdev"));
}

UTEST(launcher_online_levels, a_line_with_an_empty_version_says_none) {
  ASSERT_STREQ("", VersionLabelOfLineEndingIn("\t"));
}

UTEST(launcher_online_levels, a_line_without_a_version_says_none) {
  ASSERT_STREQ("", VersionLabelOfLineEndingIn(""));
}

UTEST(launcher_online_levels, a_line_with_a_version_that_isnt_a_release_says_unknown) {
  ASSERT_STREQ("unknown", VersionLabelOfLineEndingIn("\tbanana"));
}

UTEST(launcher_online_levels, a_line_says_a_release_as_long_as_a_version_can_be) {
  ASSERT_STREQ("v1.1234567890123", VersionLabelOfLineEndingIn("\t1.1234567890123"));
}

UTEST(launcher_online_levels, a_line_with_a_version_one_too_long_says_unknown) {
  ASSERT_STREQ("unknown", VersionLabelOfLineEndingIn("\t1.12345678901234"));
}

UTEST(launcher_online_levels, a_version_ends_at_its_line_end) {
  ASSERT_STREQ("v1.9", VersionLabelOfLineEndingIn("\t1.9\r"));
}

UTEST(launcher_online_levels, a_level_of_yours_says_the_release_it_was_made_on) {
  online_levels levels;

  FindOnlineLevels("online level: 17302\tkallum\tTide Ruins\t42\t2026-12-09\t1.9\t1_tide_ruins\n", &levels);
  ASSERT_STREQ("v1.9", levels.version_labels[0]);
}

UTEST(launcher_online_levels, a_line_ending_in_a_folder_is_a_level_of_yours_in_that_folder) {
  online_levels levels;

  FindOnlineLevels("online level: 17302\tkallum\tTide Ruins\t42\t2026-12-09\t1.9\t1_tide_ruins\n", &levels);
  ASSERT_STREQ("1_tide_ruins", levels.your_folders[0]);
}

UTEST(launcher_online_levels, a_line_without_a_folder_is_a_level_not_yours) {
  online_levels levels;

  FindOnlineLevels("online level: 1\ta\tOne\t0\t2026-12-09\t1.9\n", &levels);
  ASSERT_STREQ("", levels.your_folders[0]);
}

UTEST(launcher_online_levels, a_level_of_yours_with_no_version_is_in_its_folder) {
  online_levels levels;

  FindOnlineLevels("online level: 17302\tkallum\tTide Ruins\t42\t2026-12-09\t\t1_tide_ruins\n", &levels);
  ASSERT_STREQ("1_tide_ruins", levels.your_folders[0]);
}

UTEST(launcher_online_levels, a_folder_as_long_as_a_level_name_is_kept) {
  online_levels levels;
  char line[512], folder[SETTINGS_BOOT_LEVEL_MAX + 1];

  memset(folder, 'f', SETTINGS_BOOT_LEVEL_MAX);
  folder[SETTINGS_BOOT_LEVEL_MAX] = 0;
  snprintf(line, sizeof(line), "online level: 1\ta\tOne\t0\t2026-12-09\t1.9\t%s\n", folder);
  FindOnlineLevels(line, &levels);
  ASSERT_STREQ(folder, levels.your_folders[0]);
}

UTEST(launcher_online_levels, a_folder_ends_at_its_line_end) {
  online_levels levels;

  FindOnlineLevels("online level: 1\ta\tOne\t0\t2026-12-09\t1.9\tone_folder\r\n", &levels);
  ASSERT_STREQ("one_folder", levels.your_folders[0]);
}

UTEST(launcher_online_levels, a_folder_ends_at_the_next_field) {
  online_levels levels;

  FindOnlineLevels("online level: 1\ta\tOne\t0\t2026-12-09\t1.9\tone_folder\tmore\n", &levels);
  ASSERT_STREQ("one_folder", levels.your_folders[0]);
}

UTEST(launcher_online_levels, an_empty_folder_is_a_level_not_yours) {
  online_levels levels;

  FindOnlineLevels("online level: 1\ta\tOne\t0\t2026-12-09\t1.9\t\n", &levels);
  ASSERT_STREQ("", levels.your_folders[0]);
}

UTEST(launcher_online_levels, a_folder_longer_than_a_level_name_is_a_level_not_yours) {
  online_levels levels;
  char line[512], folder[SETTINGS_BOOT_LEVEL_MAX + 2];

  memset(folder, 'f', SETTINGS_BOOT_LEVEL_MAX + 1);
  folder[SETTINGS_BOOT_LEVEL_MAX + 1] = 0;
  snprintf(line, sizeof(line), "online level: 1\ta\tOne\t0\t2026-12-09\t1.9\t%s\n", folder);
  FindOnlineLevels(line, &levels);
  ASSERT_EQ(1, levels.count);
  ASSERT_STREQ("", levels.your_folders[0]);
}

UTEST(launcher_online_levels, each_line_is_a_level_in_order) {
  online_levels levels;

  FindOnlineLevels("online level: 1\ta\tOne\t0\t2026-12-09\r\n"
    "online level: 2\tb\tTwo\t0\t2026-12-09\r\n", &levels);
  ASSERT_EQ(2, levels.count);
  ASSERT_STREQ("One", levels.names[0]);
  ASSERT_STREQ("Two", levels.names[1]);
}

UTEST(launcher_online_levels, other_lines_arent_levels) {
  online_levels levels;

  FindOnlineLevels("no levels are online yet\n", &levels);
  ASSERT_EQ(0, levels.count);
}

UTEST(launcher_online_levels, a_line_not_all_there_yet_isnt_a_level) {
  online_levels levels;

  FindOnlineLevels("online level: 1\ta\tOne\t0\t2026-12-09\n"
    "online level: 2\tb\tTw", &levels);
  ASSERT_EQ(1, levels.count);
}

UTEST(launcher_online_levels, a_line_without_an_author_and_name_isnt_a_level) {
  online_levels levels;

  FindOnlineLevels("online level: 1\tOne\n", &levels);
  ASSERT_EQ(0, levels.count);
}

UTEST(launcher_online_levels, a_line_without_downloads_and_an_update_day_isnt_a_level) {
  online_levels levels;

  FindOnlineLevels("online level: 1\ta\tOne\n", &levels);
  ASSERT_EQ(0, levels.count);
}

UTEST(launcher_online_levels, a_line_without_an_update_day_isnt_a_level) {
  online_levels levels;

  FindOnlineLevels("online level: 1\ta\tOne\t42\n", &levels);
  ASSERT_EQ(0, levels.count);
}

UTEST(launcher_online_levels, a_line_without_a_number_for_downloads_isnt_a_level) {
  online_levels levels;

  FindOnlineLevels("online level: 1\ta\tOne\tx\t2026-12-09\n", &levels);
  ASSERT_EQ(0, levels.count);
}

UTEST(launcher_online_levels, a_line_with_more_downloads_than_fit_isnt_a_level) {
  online_levels levels;

  FindOnlineLevels("online level: 1\ta\tOne\t9999999999\t2026-12-09\n", &levels);
  ASSERT_EQ(0, levels.count);
}

UTEST(launcher_online_levels, a_line_without_a_number_for_an_id_isnt_a_level) {
  online_levels levels;

  FindOnlineLevels("online level: x\ta\tOne\t0\t2026-12-09\n", &levels);
  ASSERT_EQ(0, levels.count);
}

UTEST(launcher_online_levels, a_long_name_is_cut_short) {
  online_levels levels;
  char line[512];

  snprintf(line, sizeof(line), "online level: 1\ta\t%0300d\t0\t2026-12-09\n", 0);
  FindOnlineLevels(line, &levels);
  ASSERT_EQ(1, levels.count);
  ASSERT_EQ(ONLINE_LEVEL_TEXT_MAX - 1, static_cast<int>(strlen(levels.names[0])));
}

UTEST(launcher_online_levels, no_more_levels_are_kept_than_fit) {
  online_levels levels;
  static char output[ONLINE_LEVELS_MAX * 60 + 100];
  size_t used;
  int i;

  output[0] = 0;
  for (i = 0; i < ONLINE_LEVELS_MAX + 2; i++) {
    used = strlen(output);
    snprintf(output + used, sizeof(output) - used, "online level: %d\ta\tL\t0\t2026-12-09\n", i + 1);
  }
  FindOnlineLevels(output, &levels);
  ASSERT_EQ(ONLINE_LEVELS_MAX, levels.count);
}

UTEST(launcher_online_levels, an_id_of_0_isnt_a_level) {
  online_levels levels;

  FindOnlineLevels("online level: 0\ta\tOne\t0\t2026-12-09\n", &levels);
  ASSERT_EQ(0, levels.count);
}

UTEST(launcher_online_levels, a_download_that_got_its_level_says_it_downloaded) {
  ASSERT_TRUE(DidLevelDownload("downloaded Frosted Fork into level_src/frosted_fork\n"
    "level.cfg, line 1: scale has to be a whole number\n"));
}

UTEST(launcher_online_levels, a_download_that_couldnt_get_its_level_didnt_download) {
  const char *output = "couldn't download level 17302: the download answered 500\n";

  ASSERT_FALSE(DidLevelDownload(output));
}

UTEST(launcher_online_levels, a_download_says_it_downloaded_after_other_lines) {
  ASSERT_TRUE(DidLevelDownload("(node:1) a warning\n"
    "downloaded Frosted Fork into level_src/frosted_fork\n"));
}

#define HAS_GAME_FILES 1
#define NO_GAME_FILES 0
#define DOWNLOADED_SWAMP "downloaded Murky Swamp into level_src/murky_swamp\n"

UTEST(launcher_online_levels, a_failed_download_that_didnt_get_its_level_says_so) {
  char text[256];

  LevelDownloadFailure("couldn't download level 3: no answer\n", "Murky Swamp",
    HAS_GAME_FILES, text, sizeof(text));
  ASSERT_STREQ("Murky Swamp didn't download; the output says why.", text);
}

UTEST(launcher_online_levels, a_downloaded_level_that_didnt_build_says_so) {
  char text[256];

  LevelDownloadFailure(DOWNLOADED_SWAMP, "Murky Swamp", HAS_GAME_FILES, text,
    sizeof(text));
  ASSERT_STREQ("Murky Swamp downloaded, but didn't build; the output says why.", text);
}

UTEST(launcher_online_levels, a_download_without_the_games_files_says_to_add_them) {
  char text[256];

  LevelDownloadFailure(DOWNLOADED_SWAMP, "Murky Swamp", NO_GAME_FILES, text,
    sizeof(text));
  ASSERT_STREQ("Murky Swamp downloaded, but can't be built until the game's files "
    "are added: see the top of the launcher.", text);
}

UTEST(launcher_online_levels, a_download_that_didnt_get_its_level_shows_its_output) {
  ASSERT_TRUE(IsDownloadOutputWorthShowing("couldn't download level 3: no answer\n",
    NO_GAME_FILES));
}

UTEST(launcher_online_levels, a_downloaded_level_that_didnt_build_shows_its_output) {
  ASSERT_TRUE(IsDownloadOutputWorthShowing(DOWNLOADED_SWAMP, HAS_GAME_FILES));
}

UTEST(launcher_online_levels, a_download_without_the_games_files_hides_its_output) {
  ASSERT_FALSE(IsDownloadOutputWorthShowing(DOWNLOADED_SWAMP, NO_GAME_FILES));
}

UTEST(launcher_online_levels, a_download_went_into_the_folder_its_line_ends_with) {
  char folder[SETTINGS_BOOT_LEVEL_MAX + 1];

  DownloadedFolder("downloaded Tide Ruins into level_src/1_tide_ruins\n", folder, sizeof(folder));
  ASSERT_STREQ("1_tide_ruins", folder);
}

UTEST(launcher_online_levels, a_download_line_after_others_says_its_folder) {
  char folder[SETTINGS_BOOT_LEVEL_MAX + 1];

  DownloadedFolder("(node:1) a warning\ndownloaded One into level_src/one\nbuilding\n", folder,
    sizeof(folder));
  ASSERT_STREQ("one", folder);
}

UTEST(launcher_online_levels, a_downloaded_folder_ends_at_its_line_end) {
  char folder[SETTINGS_BOOT_LEVEL_MAX + 1];

  DownloadedFolder("downloaded One into level_src/one\r\n", folder, sizeof(folder));
  ASSERT_STREQ("one", folder);
}

UTEST(launcher_online_levels, a_name_saying_into_level_src_doesnt_end_the_folder) {
  char folder[SETTINGS_BOOT_LEVEL_MAX + 1];

  DownloadedFolder("downloaded A into level_src/b into level_src/real\n", folder, sizeof(folder));
  ASSERT_STREQ("real", folder);
}

UTEST(launcher_online_levels, output_without_a_download_line_has_no_folder) {
  char folder[SETTINGS_BOOT_LEVEL_MAX + 1] = "old";

  DownloadedFolder("couldn't download level 7: offline\n", folder, sizeof(folder));
  ASSERT_STREQ("", folder);
}

UTEST(launcher_online_levels, a_downloaded_folder_too_long_to_keep_is_no_folder) {
  char folder[4] = "old";

  DownloadedFolder("downloaded One into level_src/four\n", folder, sizeof(folder));
  ASSERT_STREQ("", folder);
}

UTEST(launcher_online_levels, a_downloaded_folder_that_just_fits_is_kept) {
  char folder[4];

  DownloadedFolder("downloaded One into level_src/abc\n", folder, sizeof(folder));
  ASSERT_STREQ("abc", folder);
}
