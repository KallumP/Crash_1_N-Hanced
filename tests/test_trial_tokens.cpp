#include "utest.h"
#include "gool.h"
#include "pc/trial_tokens.h"

#define NO_TRIAL      0
#define TRIAL_RUNNING 1

#define BOX_DROPS_EXTRA_LIFE  (97 << 8)
#define BOX_DROPS_MASK        (102 << 8)
#define EXTRA_LIFE_SUBTYPE    5
#define BOX_TYPE              34

UTEST(trial_tokens, a_box_drops_its_usual_in_place_of_a_tawna_token) {
  ASSERT_EQ((uint32_t)BOX_DROPS_USUAL, TrialTokensBoxDrop(TRIAL_RUNNING, BOX_DROPS_TAWNA_TOKEN));
}

UTEST(trial_tokens, a_box_drops_its_usual_in_place_of_a_brio_token) {
  ASSERT_EQ((uint32_t)BOX_DROPS_USUAL, TrialTokensBoxDrop(TRIAL_RUNNING, BOX_DROPS_BRIO_TOKEN));
}

UTEST(trial_tokens, a_box_drops_its_usual_in_place_of_a_cortex_token) {
  ASSERT_EQ((uint32_t)BOX_DROPS_USUAL, TrialTokensBoxDrop(TRIAL_RUNNING, BOX_DROPS_CORTEX_TOKEN));
}

UTEST(trial_tokens, a_box_drops_its_mask) {
  ASSERT_EQ((uint32_t)BOX_DROPS_MASK, TrialTokensBoxDrop(TRIAL_RUNNING, BOX_DROPS_MASK));
}

UTEST(trial_tokens, a_box_drops_its_extra_life) {
  ASSERT_EQ((uint32_t)BOX_DROPS_EXTRA_LIFE, TrialTokensBoxDrop(TRIAL_RUNNING, BOX_DROPS_EXTRA_LIFE));
}

UTEST(trial_tokens, a_box_drops_its_token_outside_a_trial) {
  ASSERT_EQ((uint32_t)BOX_DROPS_TAWNA_TOKEN, TrialTokensBoxDrop(NO_TRIAL, BOX_DROPS_TAWNA_TOKEN));
}

UTEST(trial_tokens, a_brio_token_in_the_open_is_hidden) {
  ASSERT_TRUE(TrialTokensHide(TRIAL_RUNNING, GOOL_PICKUP_TYPE, BRIO_TOKEN_SUBTYPE));
}

UTEST(trial_tokens, a_cortex_token_in_the_open_is_hidden) {
  ASSERT_TRUE(TrialTokensHide(TRIAL_RUNNING, GOOL_PICKUP_TYPE, CORTEX_TOKEN_SUBTYPE));
}

UTEST(trial_tokens, a_tawna_token_in_the_open_is_hidden) {
  ASSERT_TRUE(TrialTokensHide(TRIAL_RUNNING, GOOL_PICKUP_TYPE, TAWNA_TOKEN_SUBTYPE));
}

UTEST(trial_tokens, an_extra_life_in_the_open_is_there) {
  ASSERT_FALSE(TrialTokensHide(TRIAL_RUNNING, GOOL_PICKUP_TYPE, EXTRA_LIFE_SUBTYPE));
}

UTEST(trial_tokens, a_box_with_a_tokens_subtype_is_there) {
  ASSERT_FALSE(TrialTokensHide(TRIAL_RUNNING, BOX_TYPE, BRIO_TOKEN_SUBTYPE));
}

UTEST(trial_tokens, a_token_in_the_open_is_there_outside_a_trial) {
  ASSERT_FALSE(TrialTokensHide(NO_TRIAL, GOOL_PICKUP_TYPE, BRIO_TOKEN_SUBTYPE));
}
