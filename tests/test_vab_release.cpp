#include "utest.h"
#include "pc/sound/util.h"

#define LINEAR      0
#define EXPONENTIAL 1

UTEST(vab_release, a_linear_rate_11_release_lasts_negative_3302_timecents) {
  ASSERT_EQ(-3302, VabReleaseToTimecents(11, LINEAR));
}

UTEST(vab_release, an_exponential_rate_11_release_lasts_negative_1575_timecents) {
  ASSERT_EQ(-1575, VabReleaseToTimecents(11, EXPONENTIAL));
}

UTEST(vab_release, an_exponential_rate_15_release_lasts_3225_timecents) {
  ASSERT_EQ(3225, VabReleaseToTimecents(15, EXPONENTIAL));
}

UTEST(vab_release, a_linear_rate_20_release_lasts_7498_timecents) {
  ASSERT_EQ(7498, VabReleaseToTimecents(20, LINEAR));
}

UTEST(vab_release, the_fastest_release_is_the_soundfonts_shortest) {
  ASSERT_EQ(-12000, VabReleaseToTimecents(0, LINEAR));
}

UTEST(vab_release, the_slowest_release_is_the_soundfonts_longest) {
  ASSERT_EQ(8000, VabReleaseToTimecents(31, EXPONENTIAL));
}

UTEST(vab_release, a_rate_past_31_is_the_soundfonts_longest) {
  ASSERT_EQ(8000, VabReleaseToTimecents(255, LINEAR));
}
