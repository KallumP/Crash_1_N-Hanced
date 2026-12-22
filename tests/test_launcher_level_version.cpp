#include "utest.h"
#include "launcher/level_version.h"

/* the label shown for a level whose c1x_version.json's text is file */
static const char *LabelOf(const char *file) {
  static char label[LEVEL_VERSION_LABEL_MAX];

  LevelVersionLabel(file, label, sizeof(label));
  return label;
}

UTEST(launcher_level_version, a_level_saved_on_a_release_says_its_version) {
  ASSERT_STREQ("v1.9", LabelOf("{\"version\":\"1.9\"}\n"));
}

UTEST(launcher_level_version, a_level_saved_on_a_dev_build_says_so) {
  ASSERT_STREQ("dev build", LabelOf("{\"version\":\"dev\"}\n"));
}

UTEST(launcher_level_version, a_level_without_a_version_was_made_before_it_was_kept) {
  ASSERT_STREQ("before v1.9", LabelOf(""));
}

UTEST(launcher_level_version, spaces_around_the_version_are_read_past) {
  ASSERT_STREQ("v1.9", LabelOf("{ \"version\" : \"1.9\" }"));
}
