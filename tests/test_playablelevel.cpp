#include "utest.h"
#include "common.h"
#include "pc/playablelevel.h"

UTEST(playablelevel, a_level_is_playable) {
  ASSERT_TRUE(IsPlayableLevel(LID_BOULDERS));
}

UTEST(playablelevel, the_title_isnt_playable) {
  ASSERT_FALSE(IsPlayableLevel(LID_TITLE));
}

UTEST(playablelevel, the_level_end_screen_isnt_playable) {
  ASSERT_FALSE(IsPlayableLevel(LID_LEVELEND));
}

UTEST(playablelevel, the_intro_isnt_playable) {
  ASSERT_FALSE(IsPlayableLevel(LID_INTRO));
}

UTEST(playablelevel, the_ending_isnt_playable) {
  ASSERT_FALSE(IsPlayableLevel(LID_GAMEWIN));
}
