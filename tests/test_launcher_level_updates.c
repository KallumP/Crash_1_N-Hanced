#include <string.h>
#include "utest.h"
#include "launcher/level_updates.h"
#include "test_tools_command.h"

/* a level's line, as levelUpdates.test.ts checks the tools write it */
#define TIDE_RUINS_LINE "level update: 1_tide_ruins\t17302\n"

/* the line of a level whose folder is length a's, into line (size long) */
static void LineWithFolderLength(char *line, size_t size, int length) {
  char folder[256];

  memset(folder, 'a', length);
  folder[length] = 0;
  snprintf(line, size, "level update: %s\t1\n", folder);
}

UTEST(launcher_level_updates, the_check_runs_from_the_tools) {
  char command[512];

  ASSERT_TRUE(CheckLevelUpdatesCommand(REPO, command, sizeof(command)));
  ASSERT_STREQ(TOOLS " check-level-updates", command);
}

UTEST(launcher_level_updates, a_line_is_a_levels_folder_and_id) {
  level_updates updates;

  FindLevelUpdates(TIDE_RUINS_LINE, &updates);
  ASSERT_EQ(1, updates.count);
  ASSERT_STREQ("1_tide_ruins", updates.names[0]);
  ASSERT_EQ(17302, updates.ids[0]);
}

UTEST(launcher_level_updates, each_line_is_a_level_in_order) {
  level_updates updates;

  FindLevelUpdates("level update: tide\t1\nlevel update: cave\t2\n", &updates);
  ASSERT_EQ(2, updates.count);
  ASSERT_STREQ("tide", updates.names[0]);
  ASSERT_STREQ("cave", updates.names[1]);
}

UTEST(launcher_level_updates, a_line_may_end_in_crlf) {
  level_updates updates;

  FindLevelUpdates("level update: tide\t1\r\nlevel update: cave\t2\r\n", &updates);
  ASSERT_EQ(2, updates.count);
  ASSERT_EQ(2, updates.ids[1]);
}

UTEST(launcher_level_updates, other_lines_arent_updates) {
  level_updates updates;

  FindLevelUpdates("couldn't check the downloaded levels for updates: down\n", &updates);
  ASSERT_EQ(0, updates.count);
}

UTEST(launcher_level_updates, a_line_not_all_there_yet_isnt_an_update) {
  level_updates updates;

  FindLevelUpdates("level update: tide\t1\nlevel update: cave\t2", &updates);
  ASSERT_EQ(1, updates.count);
}

UTEST(launcher_level_updates, a_line_without_a_tab_isnt_an_update) {
  level_updates updates;

  FindLevelUpdates("level update: tide\n", &updates);
  ASSERT_EQ(0, updates.count);
}

UTEST(launcher_level_updates, a_line_without_a_number_for_an_id_isnt_an_update) {
  level_updates updates;

  FindLevelUpdates("level update: tide\tx\n", &updates);
  ASSERT_EQ(0, updates.count);
}

UTEST(launcher_level_updates, a_line_with_more_after_its_id_isnt_an_update) {
  level_updates updates;

  FindLevelUpdates("level update: tide\t12x\n", &updates);
  ASSERT_EQ(0, updates.count);
}

UTEST(launcher_level_updates, an_id_of_nine_digits_is_read) {
  level_updates updates;

  FindLevelUpdates("level update: tide\t999999999\n", &updates);
  ASSERT_EQ(999999999, updates.ids[0]);
}

UTEST(launcher_level_updates, an_id_of_ten_digits_isnt_an_update) {
  level_updates updates;

  FindLevelUpdates("level update: tide\t1000000000\n", &updates);
  ASSERT_EQ(0, updates.count);
}

UTEST(launcher_level_updates, a_folder_as_long_as_a_level_name_is_kept) {
  level_updates updates;
  char line[512];

  LineWithFolderLength(line, sizeof(line), SETTINGS_BOOT_LEVEL_MAX);
  FindLevelUpdates(line, &updates);
  ASSERT_EQ(1, updates.count);
}

UTEST(launcher_level_updates, a_folder_longer_than_a_level_name_isnt_an_update) {
  level_updates updates;
  char line[512];

  LineWithFolderLength(line, sizeof(line), SETTINGS_BOOT_LEVEL_MAX + 1);
  FindLevelUpdates(line, &updates);
  ASSERT_EQ(0, updates.count);
}

UTEST(launcher_level_updates, no_more_updates_are_kept_than_there_are_levels) {
  static level_updates updates;
  static char output[(CUSTOM_LEVELS_MAX + 1) * 32];
  size_t used;
  int i;

  used = 0;
  for (i = 0; i <= CUSTOM_LEVELS_MAX; i++) {
    used += snprintf(output + used, sizeof(output) - used, "level update: l%d\t1\n", i);
  }
  FindLevelUpdates(output, &updates);
  ASSERT_EQ(CUSTOM_LEVELS_MAX, updates.count);
}

UTEST(launcher_level_updates, a_level_with_an_update_has_its_mods_id) {
  level_updates updates;

  FindLevelUpdates("level update: tide\t1\nlevel update: cave\t2\n", &updates);
  ASSERT_EQ(2, UpdatableModId(&updates, "cave"));
}

UTEST(launcher_level_updates, a_level_without_an_update_has_no_mod_id) {
  level_updates updates;

  FindLevelUpdates(TIDE_RUINS_LINE, &updates);
  ASSERT_EQ(0, UpdatableModId(&updates, "cave"));
}

UTEST(launcher_level_updates, a_check_that_failed_leaves_the_updates_as_they_were) {
  level_updates updates;

  FindLevelUpdates(TIDE_RUINS_LINE, &updates);
  ReadUpdateCheck("couldn't check for level updates: offline\n", 1, &updates);
  ASSERT_EQ(17302, UpdatableModId(&updates, "1_tide_ruins"));
}

UTEST(launcher_level_updates, a_check_that_worked_replaces_the_updates) {
  level_updates updates;

  FindLevelUpdates(TIDE_RUINS_LINE, &updates);
  ReadUpdateCheck("", 0, &updates);
  ASSERT_EQ(0, updates.count);
}
