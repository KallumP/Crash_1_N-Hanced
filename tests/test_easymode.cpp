#include "utest.h"
#include "pc/easymode.h"

#define OTHER_EXEC_EID 0x4c5366cd /* CardC */

UTEST(easymode, the_gem_check_sees_no_deaths_in_easy_mode) {
  ASSERT_EQ(0u, EasyModeDeathsRead(1, EASY_MODE_GEM_EXEC_EID, 3 << 8));
}

UTEST(easymode, the_gem_check_sees_the_deaths_without_easy_mode) {
  ASSERT_EQ(3u << 8, EasyModeDeathsRead(0, EASY_MODE_GEM_EXEC_EID, 3 << 8));
}

UTEST(easymode, another_object_sees_the_deaths_in_easy_mode) {
  ASSERT_EQ(3u << 8, EasyModeDeathsRead(1, OTHER_EXEC_EID, 3 << 8));
}

UTEST(easymode, an_object_with_no_exec_sees_the_deaths_in_easy_mode) {
  ASSERT_EQ(3u << 8, EasyModeDeathsRead(1, 0, 3 << 8));
}

UTEST(easymode, a_respawn_starts_from_the_checkpoints_boxes_in_easy_mode) {
  ASSERT_EQ(22 << 8, EasyModeRespawnBoxes(1, 0, 22 << 8));
}

UTEST(easymode, a_respawn_keeps_the_games_boxes_without_easy_mode) {
  ASSERT_EQ(0, EasyModeRespawnBoxes(0, 0, 22 << 8));
}

UTEST(easymode, a_respawn_starts_from_no_boxes_when_the_checkpoint_had_none) {
  ASSERT_EQ(0, EasyModeRespawnBoxes(1, 5 << 8, 0));
}

UTEST(easymode, a_switch_hit_by_the_checkpoint_stays_hit_in_easy_mode) {
  uint32_t spawns[1] = { 0 };
  const uint32_t checkpoint[1] = { EASY_MODE_FILL_BIT };

  EasyModeKeepFills(1, spawns, checkpoint, 1);
  ASSERT_EQ((uint32_t)EASY_MODE_FILL_BIT, spawns[0]);
}

UTEST(easymode, a_switch_hit_after_the_checkpoint_comes_back_in_easy_mode) {
  uint32_t spawns[1] = { 0 };
  const uint32_t checkpoint[1] = { 0 };

  EasyModeKeepFills(1, spawns, checkpoint, 1);
  ASSERT_EQ(0u, spawns[0]);
}

UTEST(easymode, keeping_fills_leaves_a_spawns_other_bits_as_the_respawn_left_them) {
  uint32_t spawns[1] = { 0x9 };
  const uint32_t checkpoint[1] = { 0x2 | EASY_MODE_FILL_BIT };

  EasyModeKeepFills(1, spawns, checkpoint, 1);
  ASSERT_EQ(0x9u | EASY_MODE_FILL_BIT, spawns[0]);
}

UTEST(easymode, the_last_spawn_keeps_its_fill_in_easy_mode) {
  uint32_t spawns[3] = { 0, 0, 0 };
  const uint32_t checkpoint[3] = { 0, 0, EASY_MODE_FILL_BIT };

  EasyModeKeepFills(1, spawns, checkpoint, 3);
  ASSERT_EQ((uint32_t)EASY_MODE_FILL_BIT, spawns[2]);
}

UTEST(easymode, no_spawns_are_touched_past_the_count) {
  uint32_t spawns[2] = { 0, 0 };
  const uint32_t checkpoint[2] = { EASY_MODE_FILL_BIT, EASY_MODE_FILL_BIT };

  EasyModeKeepFills(1, spawns, checkpoint, 1);
  ASSERT_EQ(0u, spawns[1]);
}

UTEST(easymode, a_switch_hit_by_the_checkpoint_comes_back_without_easy_mode) {
  uint32_t spawns[1] = { 0 };
  const uint32_t checkpoint[1] = { EASY_MODE_FILL_BIT };

  EasyModeKeepFills(0, spawns, checkpoint, 1);
  ASSERT_EQ(0u, spawns[0]);
}
