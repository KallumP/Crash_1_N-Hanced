#include <string.h>
#include "utest.h"
#include "launcher/level_updates.h"
#include "test_tools_command.h"

UTEST(launcher_level_updates, the_check_runs_from_the_tools) {
  char command[512];

  ASSERT_TRUE(CheckLevelUpdatesCommand(REPO, command, sizeof(command)));
  ASSERT_STREQ(TOOLS " check-level-updates", command);
}

UTEST(launcher_level_updates, a_line_is_a_levels_folder_and_id) {
  level_updates updates;

  FindLevelUpdates("level update: 1_tide_ruins\t17302\n", &updates);
  ASSERT_EQ(1, updates.count);
  ASSERT_STREQ("1_tide_ruins", updates.names[0]);
  ASSERT_EQ(17302, updates.ids[0]);
}

UTEST(launcher_level_updates, each_line_is_a_level) {
  level_updates updates;

  FindLevelUpdates("level update: tide\t1\r\nlevel update: cave\t2\r\n", &updates);
  ASSERT_EQ(2, updates.count);
  ASSERT_STREQ("cave", updates.names[1]);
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

UTEST(launcher_level_updates, a_line_without_a_number_for_an_id_isnt_an_update) {
  level_updates updates;

  FindLevelUpdates("level update: tide\tx\n", &updates);
  ASSERT_EQ(0, updates.count);
}

UTEST(launcher_level_updates, a_folder_too_long_to_keep_isnt_an_update) {
  level_updates updates;
  char line[512];

  snprintf(line, sizeof(line), "level update: %0300d\t1\n", 0);
  FindLevelUpdates(line, &updates);
  ASSERT_EQ(0, updates.count);
}

UTEST(launcher_level_updates, no_more_updates_are_kept_than_fit) {
  static level_updates updates;
  static char output[CUSTOM_LEVELS_MAX * 40 + 100];
  size_t used;
  int i;

  used = 0;
  for (i = 0; i < CUSTOM_LEVELS_MAX + 5; i++) {
    used += snprintf(output + used, sizeof(output) - used, "level update: l%d\t%d\n",
      i, i + 1);
  }
  FindLevelUpdates(output, &updates);
  ASSERT_EQ(CUSTOM_LEVELS_MAX, updates.count);
}

UTEST(launcher_level_updates, a_level_with_an_update_has_its_id) {
  level_updates updates;

  FindLevelUpdates("level update: tide\t17302\n", &updates);
  ASSERT_EQ(17302, LevelUpdateId(&updates, "tide"));
}

UTEST(launcher_level_updates, a_level_without_an_update_has_no_id) {
  level_updates updates;

  FindLevelUpdates("level update: tide\t17302\n", &updates);
  ASSERT_EQ(0, LevelUpdateId(&updates, "cave"));
}
