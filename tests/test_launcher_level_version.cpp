#include "utest.h"
#include "launcher/level_version.h"

/* the label shown for a level whose level.cfg's text is cfg */
static const char *LabelOf(const char *cfg) {
  static char label[LEVEL_VERSION_LABEL_MAX];

  LevelVersionLabel(cfg, label, sizeof(label));
  return label;
}

UTEST(launcher_level_version, a_level_saved_on_a_release_says_its_version) {
  ASSERT_STREQ("made on v1.9", LabelOf("turn = 0\nc1x_version = 1.9\n"));
}

UTEST(launcher_level_version, a_level_saved_on_a_dev_build_says_so) {
  ASSERT_STREQ("made on a dev build", LabelOf("c1x_version = dev\n"));
}

UTEST(launcher_level_version, a_level_without_a_version_was_made_before_it_was_kept) {
  ASSERT_STREQ("made before v1.9", LabelOf("turn = 0\n"));
}
