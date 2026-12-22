#include "utest.h"
#include "launcher/level_editor.h"

#ifdef _WIN32
#define TOOLS "c1x_tools.exe"
#else
#define TOOLS "c1x_tools"
#endif

UTEST(launcher_level_editor, a_dev_build_runs_it_from_the_tools_without_a_version) {
  char command[512];

  ASSERT_TRUE(LevelEditorCommand("C:/games/c1x", "", command, sizeof(command)));
#ifdef _WIN32
  ASSERT_STREQ("\"C:/games/c1x/build/" TOOLS "\" editor", command);
#else
  ASSERT_STREQ("'C:/games/c1x/build/" TOOLS "' editor", command);
#endif
}

UTEST(launcher_level_editor, a_release_runs_it_with_its_version) {
  char command[512];

  ASSERT_TRUE(LevelEditorCommand("C:/games/c1x", "1.9", command, sizeof(command)));
#ifdef _WIN32
  ASSERT_STREQ("\"C:/games/c1x/build/" TOOLS "\" editor 1.9", command);
#else
  ASSERT_STREQ("'C:/games/c1x/build/" TOOLS "' editor 1.9", command);
#endif
}
