#include "utest.h"
#include "pc/title_map.h"

#define NO_MAP_LEVEL 99

UTEST(title_map, a_new_game_starts_on_island_1) {
  ASSERT_STREQ("1a_pZ", TitleMapZone(NO_MAP_LEVEL));
}

UTEST(title_map, the_first_stop_is_on_island_1) {
  ASSERT_STREQ("1a_pZ", TitleMapZone(1));
}

UTEST(title_map, the_stop_before_9_is_on_island_1) {
  ASSERT_STREQ("1a_pZ", TitleMapZone(8));
}

UTEST(title_map, stop_9_has_its_own_island_1_zone) {
  ASSERT_STREQ("1e_pZ", TitleMapZone(9));
}

UTEST(title_map, stop_10_is_on_island_2) {
  ASSERT_STREQ("2b_pZ", TitleMapZone(10));
}

UTEST(title_map, stop_17_is_on_island_2) {
  ASSERT_STREQ("2b_pZ", TitleMapZone(17));
}

UTEST(title_map, stop_18_is_on_island_3) {
  ASSERT_STREQ("3a_pZ", TitleMapZone(18));
}

UTEST(title_map, the_last_stop_is_on_island_3) {
  ASSERT_STREQ("3a_pZ", TitleMapZone(31));
}

UTEST(title_map, the_stop_back_from_fumbling_in_the_dark_is_on_island_3) {
  ASSERT_STREQ("3a_pZ", TitleMapZone(41));
}

UTEST(title_map, stop_49_is_on_island_3) {
  ASSERT_STREQ("3a_pZ", TitleMapZone(49));
}

UTEST(title_map, whole_hogs_stop_is_on_island_2) {
  ASSERT_STREQ("2b_pZ", TitleMapZone(50));
}

UTEST(title_map, the_stop_back_from_whole_hog_is_on_island_2) {
  ASSERT_STREQ("2b_pZ", TitleMapZone(51));
}
