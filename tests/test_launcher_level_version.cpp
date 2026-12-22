#include "utest.h"
#include "launcher/level_version.h"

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

UTEST(launcher_level_version, a_level_without_a_version_file_says_nothing) {
  ASSERT_STREQ("", LabelOf(""));
}

UTEST(launcher_level_version, spaces_around_the_version_are_read_past) {
  ASSERT_STREQ("v1.9", LabelOf("{ \"version\" : \"1.9\" }"));
}

UTEST(launcher_level_version, a_file_with_no_version_in_it_is_unknown) {
  ASSERT_STREQ("unknown", LabelOf("{}"));
}

UTEST(launcher_level_version, a_version_that_isnt_a_release_or_dev_is_unknown) {
  ASSERT_STREQ("unknown", LabelOf("{\"version\":\"banana\"}"));
}

UTEST(launcher_level_version, an_empty_version_is_unknown) {
  ASSERT_STREQ("unknown", LabelOf("{\"version\":\"\"}"));
}

UTEST(launcher_level_version, a_version_given_as_a_number_is_unknown) {
  ASSERT_STREQ("unknown", LabelOf("{\"version\":1.9}"));
}

UTEST(launcher_level_version, a_version_with_no_closing_quote_is_unknown) {
  ASSERT_STREQ("unknown", LabelOf("{\"version\":\"1.9"));
}

UTEST(launcher_level_version, a_version_too_long_to_be_a_release_is_unknown) {
  ASSERT_STREQ("unknown", LabelOf("{\"version\":\"1.99999999999999999999\"}"));
}
