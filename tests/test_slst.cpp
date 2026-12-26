#include "utest.h"
#include "slst.h"

/* the sizes the original game gives its sort lists: 2610 polygons for the
   title and intro, 1460 for every other level */
UTEST(slst, the_games_own_levels_keep_the_original_sort_list_sizes) {
  ASSERT_EQ(1460, SlstPolyIdCount(LID_NSANITYBEACH));
  ASSERT_EQ(2610, SlstPolyIdCount(LID_TITLE));
  ASSERT_EQ(2610, SlstPolyIdCount(LID_INTRO));
}

UTEST(slst, custom_levels_list_up_to_16383_polygons) {
  ASSERT_EQ(16383, SlstPolyIdCount(LID_TEST));
}
