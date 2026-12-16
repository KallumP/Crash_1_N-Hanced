#include "utest.h"
#include "common.h"
#include "pc/widescreen.h"

UTEST(widescreen, a_level_is_wide_with_the_setting_on) {
  ASSERT_TRUE(WidescreenApplies(1, LID_NSANITYBEACH));
}

UTEST(widescreen, a_level_isnt_wide_with_the_setting_off) {
  ASSERT_FALSE(WidescreenApplies(0, LID_NSANITYBEACH));
}

UTEST(widescreen, the_title_and_its_map_arent_wide) {
  ASSERT_FALSE(WidescreenApplies(1, LID_TITLE));
}

UTEST(widescreen, a_levels_end_screen_isnt_wide) {
  ASSERT_FALSE(WidescreenApplies(1, LID_LEVELEND));
}
