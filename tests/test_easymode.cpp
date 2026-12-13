#include <string.h>
#include "utest.h"
#include "pc/easymode.h"

#define OTHER_EXEC_EID 0x4c5366cd /* CardC */
#define LEVEL          9          /* N. Sanity Beach */
#define OTHER_TYPE     0x3        /* an entity that isn't a box */

/* a level's spawns past the noted boxes, to see nothing is written there */
static struct {
  easy_mode_boxes boxes;
  uint8_t after[EASY_MODE_SPAWN_COUNT];
} noted;

static easy_mode_boxes *NoBoxes() {
  memset(&noted, 0, sizeof(noted));
  return &noted.boxes;
}

/* boxes with spawn id 7 of LEVEL a box */
static easy_mode_boxes *BoxSeven() {
  easy_mode_boxes *boxes;

  boxes = NoBoxes();
  EasyModeSeeEntity(boxes, LEVEL, 7, EASY_MODE_BOX_TYPE);
  return boxes;
}

/* spawn id 7's bits after a respawn that left it with before, when it had at_death at the death */
static uint32_t KeptSeven(int easy, easy_mode_boxes *boxes, int checkpoint, uint32_t before, uint32_t at_death) {
  uint32_t spawns[8] = { 0 }, spawns_at_death[8] = { 0 };

  spawns[7] = before;
  spawns_at_death[7] = at_death;
  EasyModeKeepBoxes(easy, boxes, LEVEL, checkpoint, spawns, spawns_at_death, 8);
  return spawns[7];
}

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

UTEST(easymode, a_box_entity_is_noted_as_a_box) {
  ASSERT_EQ(1, BoxSeven()->is_box[LEVEL][7]);
}

UTEST(easymode, another_entity_is_noted_as_not_a_box) {
  easy_mode_boxes *boxes;

  boxes = BoxSeven();
  EasyModeSeeEntity(boxes, LEVEL, 7, OTHER_TYPE);
  ASSERT_EQ(0, boxes->is_box[LEVEL][7]);
}

UTEST(easymode, a_box_in_one_level_isnt_noted_in_another) {
  ASSERT_EQ(0, BoxSeven()->is_box[LEVEL + 1][7]);
}

UTEST(easymode, the_last_spawn_id_is_noted) {
  easy_mode_boxes *boxes;

  boxes = NoBoxes();
  EasyModeSeeEntity(boxes, LEVEL, EASY_MODE_SPAWN_COUNT - 1, EASY_MODE_BOX_TYPE);
  ASSERT_EQ(1, boxes->is_box[LEVEL][EASY_MODE_SPAWN_COUNT - 1]);
}

UTEST(easymode, a_spawn_id_past_the_count_isnt_noted) {
  easy_mode_boxes *boxes;

  boxes = NoBoxes();
  EasyModeSeeEntity(boxes, LEVEL, EASY_MODE_SPAWN_COUNT, EASY_MODE_BOX_TYPE);
  ASSERT_EQ(0, boxes->is_box[LEVEL + 1][0]);
}

UTEST(easymode, a_level_past_the_count_isnt_noted) {
  EasyModeSeeEntity(NoBoxes(), EASY_MODE_LID_COUNT, 7, EASY_MODE_BOX_TYPE);
  ASSERT_EQ(0, noted.after[7]);
}

UTEST(easymode, a_box_broken_at_the_death_stays_broken_in_easy_mode) {
  ASSERT_EQ((uint32_t)EASY_MODE_BROKEN_BIT,
    KeptSeven(1, BoxSeven(), EASY_MODE_NO_CHECKPOINT, 0, EASY_MODE_BROKEN_BIT));
}

UTEST(easymode, a_box_filled_in_at_the_death_stays_filled_in_in_easy_mode) {
  ASSERT_EQ((uint32_t)EASY_MODE_FILL_BIT,
    KeptSeven(1, BoxSeven(), EASY_MODE_NO_CHECKPOINT, 0, EASY_MODE_FILL_BIT));
}

UTEST(easymode, a_box_whole_at_the_death_stays_whole_in_easy_mode) {
  ASSERT_EQ(0u, KeptSeven(1, BoxSeven(), EASY_MODE_NO_CHECKPOINT, 0, 0));
}

UTEST(easymode, the_checkpoint_comes_back_to_count_itself_again_in_easy_mode) {
  ASSERT_EQ(0u, KeptSeven(1, BoxSeven(), 7, 0, EASY_MODE_BROKEN_BIT));
}

UTEST(easymode, a_box_that_isnt_the_checkpoint_stays_broken_in_easy_mode) {
  ASSERT_EQ((uint32_t)EASY_MODE_BROKEN_BIT, KeptSeven(1, BoxSeven(), 6, 0, EASY_MODE_BROKEN_BIT));
}

UTEST(easymode, an_object_that_isnt_a_box_comes_back_in_easy_mode) {
  ASSERT_EQ(0u, KeptSeven(1, NoBoxes(), EASY_MODE_NO_CHECKPOINT, 0, EASY_MODE_BROKEN_BIT));
}

UTEST(easymode, keeping_a_box_takes_only_its_broken_and_filled_bits_from_the_death) {
  ASSERT_EQ(0x1u | EASY_MODE_BROKEN_BIT | EASY_MODE_FILL_BIT,
    KeptSeven(1, BoxSeven(), EASY_MODE_NO_CHECKPOINT, 0x1, 0x8 | EASY_MODE_BROKEN_BIT | EASY_MODE_FILL_BIT));
}

UTEST(easymode, a_box_broken_at_the_death_comes_back_without_easy_mode) {
  ASSERT_EQ(0u, KeptSeven(0, BoxSeven(), EASY_MODE_NO_CHECKPOINT, 0, EASY_MODE_BROKEN_BIT));
}

UTEST(easymode, no_spawns_are_kept_past_the_count) {
  easy_mode_boxes *boxes;
  uint32_t spawns[8] = { 0 }, spawns_at_death[8] = { 0 };

  boxes = BoxSeven();
  spawns_at_death[7] = EASY_MODE_BROKEN_BIT;
  EasyModeKeepBoxes(1, boxes, LEVEL, EASY_MODE_NO_CHECKPOINT, spawns, spawns_at_death, 7);
  ASSERT_EQ(0u, spawns[7]);
}

UTEST(easymode, a_level_past_the_count_keeps_no_boxes) {
  uint32_t spawns[8] = { 0 }, spawns_at_death[8] = { 0 };

  NoBoxes();
  noted.after[7] = 1;
  spawns_at_death[7] = EASY_MODE_BROKEN_BIT;
  EasyModeKeepBoxes(1, &noted.boxes, EASY_MODE_LID_COUNT, EASY_MODE_NO_CHECKPOINT, spawns, spawns_at_death, 8);
  ASSERT_EQ(0u, spawns[7]);
}

UTEST(easymode, a_respawn_keeps_the_deaths_boxes_in_easy_mode) {
  ASSERT_EQ(48 << 8, EasyModeRespawnBoxes(1, 0, 48 << 8, 0));
}

UTEST(easymode, a_respawn_at_a_checkpoint_keeps_the_deaths_boxes_less_the_checkpoint_in_easy_mode) {
  ASSERT_EQ(47 << 8, EasyModeRespawnBoxes(1, 0, 48 << 8, 1));
}

UTEST(easymode, a_respawn_at_a_checkpoint_with_no_boxes_starts_from_none_in_easy_mode) {
  ASSERT_EQ(0, EasyModeRespawnBoxes(1, 0, 0, 1));
}

UTEST(easymode, a_respawn_keeps_the_games_boxes_without_easy_mode) {
  ASSERT_EQ(0, EasyModeRespawnBoxes(0, 0, 48 << 8, 1));
}
