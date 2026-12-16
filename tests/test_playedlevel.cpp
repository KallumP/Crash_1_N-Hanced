#include "utest.h"
#include "common.h"
#include "pc/playedlevel.h"

UTEST(playedlevel, a_level_is_played) {
  ASSERT_TRUE(IsPlayedLevel(LID_BOULDERS));
}

UTEST(playedlevel, the_title_isnt_played) {
  ASSERT_FALSE(IsPlayedLevel(LID_TITLE));
}

UTEST(playedlevel, the_level_end_screen_isnt_played) {
  ASSERT_FALSE(IsPlayedLevel(LID_LEVELEND));
}

UTEST(playedlevel, the_intro_isnt_played) {
  ASSERT_FALSE(IsPlayedLevel(LID_INTRO));
}

UTEST(playedlevel, the_ending_isnt_played) {
  ASSERT_FALSE(IsPlayedLevel(LID_GAMEWIN));
}
