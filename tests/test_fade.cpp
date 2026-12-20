#include "utest.h"
#include "pc/fade.h"

#define STEP 32

UTEST(fade, no_fade_draws_nothing) {
  ASSERT_EQ(FADE_NO_OVERLAY, FadeStep(0, STEP, 1).brightness);
}

UTEST(fade, a_fade_to_black_steps_towards_black) {
  ASSERT_EQ(-192, FadeStep(-224, STEP, 1).counter);
}

UTEST(fade, a_fade_to_black_darkens_by_a_step) {
  ASSERT_EQ(64, FadeStep(-224, STEP, 1).brightness);
}

UTEST(fade, a_fade_to_black_that_ends_holds_black) {
  ASSERT_EQ(-2, FadeStep(-STEP, STEP, 1).counter);
}

UTEST(fade, a_fade_to_black_that_ends_draws_black) {
  ASSERT_EQ(256, FadeStep(-STEP, STEP, 1).brightness);
}

UTEST(fade, a_fade_to_black_that_ends_clears_when_it_isnt_held) {
  ASSERT_EQ(0, FadeStep(-STEP, STEP, 0).counter);
}

UTEST(fade, a_held_black_screen_settles_on_minus_one) {
  ASSERT_EQ(-1, FadeStep(-2, STEP, 1).counter);
}

UTEST(fade, a_held_black_screen_draws_black) {
  ASSERT_EQ(256, FadeStep(-1, STEP, 1).brightness);
}

UTEST(fade, a_fade_in_steps_towards_clear) {
  ASSERT_EQ(256, FadeStep(288, STEP, 1).counter);
}

UTEST(fade, a_fade_in_draws_its_new_brightness) {
  ASSERT_EQ(256, FadeStep(288, STEP, 1).brightness);
}
