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
  EasyModeSeeEntity(boxes, LEVEL, 7, EASY_MODE_BOX_TYPE, 0);
  return boxes;
}

/* spawn id 7's bits after a respawn that left it with before, when the respawn point saved it with saved */
static uint32_t KeptSeven(int easy, easy_mode_boxes *boxes, uint32_t before, uint32_t saved) {
  uint32_t spawns[EASY_MODE_SPAWN_COUNT] = { 0 }, saved_spawns[EASY_MODE_SPAWN_COUNT] = { 0 };

  spawns[7] = before;
  saved_spawns[7] = saved;
  EasyModeKeepBoxes(easy, boxes, LEVEL, spawns, saved_spawns);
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
  ASSERT_EQ(EASY_MODE_BOX, BoxSeven()->kind[LEVEL][7]);
}

/* boxes with spawn id 7 of LEVEL a checkpoint */
static easy_mode_boxes *CheckpointSeven() {
  easy_mode_boxes *boxes;

  boxes = NoBoxes();
  EasyModeSeeEntity(boxes, LEVEL, 7, EASY_MODE_BOX_TYPE, EASY_MODE_CHECKPOINT_SUBTYPE);
  return boxes;
}

UTEST(easymode, a_checkpoint_is_noted_as_a_checkpoint) {
  ASSERT_EQ(EASY_MODE_CHECKPOINT, CheckpointSeven()->kind[LEVEL][7]);
}

UTEST(easymode, another_entity_is_noted_as_not_a_box) {
  easy_mode_boxes *boxes;

  boxes = BoxSeven();
  EasyModeSeeEntity(boxes, LEVEL, 7, OTHER_TYPE, 0);
  ASSERT_EQ(EASY_MODE_NOT_A_BOX, boxes->kind[LEVEL][7]);
}

UTEST(easymode, a_box_in_one_level_isnt_noted_in_another) {
  ASSERT_EQ(EASY_MODE_NOT_A_BOX, BoxSeven()->kind[LEVEL + 1][7]);
}

UTEST(easymode, the_last_spawn_id_is_noted) {
  easy_mode_boxes *boxes;

  boxes = NoBoxes();
  EasyModeSeeEntity(boxes, LEVEL, EASY_MODE_SPAWN_COUNT - 1, EASY_MODE_BOX_TYPE, 0);
  ASSERT_EQ(EASY_MODE_BOX, boxes->kind[LEVEL][EASY_MODE_SPAWN_COUNT - 1]);
}

UTEST(easymode, a_spawn_id_past_the_count_isnt_noted) {
  easy_mode_boxes *boxes;

  boxes = NoBoxes();
  EasyModeSeeEntity(boxes, LEVEL, EASY_MODE_SPAWN_COUNT, EASY_MODE_BOX_TYPE, 0);
  ASSERT_EQ(EASY_MODE_NOT_A_BOX, boxes->kind[LEVEL + 1][0]);
}

UTEST(easymode, a_level_past_the_count_isnt_noted) {
  EasyModeSeeEntity(NoBoxes(), EASY_MODE_LID_COUNT, 7, EASY_MODE_BOX_TYPE, 0);
  ASSERT_EQ(0, noted.after[7]);
}

UTEST(easymode, a_box_broken_at_the_respawn_point_stays_broken_in_easy_mode) {
  ASSERT_EQ((uint32_t)EASY_MODE_BROKEN_BIT, KeptSeven(1, BoxSeven(), 0, EASY_MODE_BROKEN_BIT));
}

UTEST(easymode, a_box_filled_in_at_the_respawn_point_stays_filled_in_in_easy_mode) {
  ASSERT_EQ((uint32_t)EASY_MODE_FILL_BIT, KeptSeven(1, BoxSeven(), 0, EASY_MODE_FILL_BIT));
}

UTEST(easymode, a_box_whole_at_the_respawn_point_comes_back_in_easy_mode) {
  ASSERT_EQ(0u, KeptSeven(1, BoxSeven(), 0, 0));
}

UTEST(easymode, an_object_that_isnt_a_box_comes_back_in_easy_mode) {
  ASSERT_EQ(0u, KeptSeven(1, NoBoxes(), 0, EASY_MODE_BROKEN_BIT));
}

UTEST(easymode, keeping_a_box_leaves_its_other_bits) {
  ASSERT_EQ(0x1u | EASY_MODE_BROKEN_BIT, KeptSeven(1, BoxSeven(), 0x1, EASY_MODE_BROKEN_BIT));
}

UTEST(easymode, keeping_a_box_takes_no_hit_bit_from_the_respawn_point) {
  ASSERT_EQ(0u, KeptSeven(1, BoxSeven(), 0, EASY_MODE_HIT_BIT));
}

UTEST(easymode, a_box_broken_at_the_respawn_point_comes_back_without_easy_mode) {
  ASSERT_EQ(0u, KeptSeven(0, BoxSeven(), 0, EASY_MODE_BROKEN_BIT));
}

UTEST(easymode, a_level_past_the_count_keeps_no_boxes) {
  uint32_t spawns[EASY_MODE_SPAWN_COUNT] = { 0 }, saved_spawns[EASY_MODE_SPAWN_COUNT] = { 0 };

  NoBoxes();
  noted.after[7] = 1;
  saved_spawns[7] = EASY_MODE_BROKEN_BIT;
  EasyModeKeepBoxes(1, &noted.boxes, EASY_MODE_LID_COUNT, spawns, saved_spawns);
  ASSERT_EQ(0u, spawns[7]);
}

static easy_mode_counts counts;

/* counts for LEVEL, none counted */
static easy_mode_counts *NoCounts() {
  memset(&counts, 0xff, sizeof(counts));
  EasyModeForgetCounts(&counts, LEVEL);
  return &counts;
}

/* counts for lid restarted from a respawn point that saved spawn id 7 as saved */
static easy_mode_counts *RestartFromSeven(easy_mode_boxes *boxes, uint32_t lid, uint32_t saved) {
  uint32_t saved_spawns[EASY_MODE_SPAWN_COUNT] = { 0 };

  saved_spawns[7] = saved;
  EasyModeRestartCounts(&counts, boxes, lid, saved_spawns);
  return &counts;
}

static easy_mode_counts *CountsFromSeven(easy_mode_boxes *boxes, uint32_t saved) {
  NoCounts();
  return RestartFromSeven(boxes, LEVEL, saved);
}

UTEST(easymode, a_box_counts_the_first_time_in_easy_mode) {
  ASSERT_EQ(1, EasyModeCountOnce(1, NoCounts(), BoxSeven(), LEVEL, 7));
}

UTEST(easymode, a_box_doesnt_count_again_in_easy_mode) {
  easy_mode_boxes *boxes;

  boxes = BoxSeven();
  EasyModeCountOnce(1, NoCounts(), boxes, LEVEL, 7);
  ASSERT_EQ(0, EasyModeCountOnce(1, &counts, boxes, LEVEL, 7));
}

UTEST(easymode, a_box_counts_again_without_easy_mode) {
  easy_mode_boxes *boxes;

  boxes = BoxSeven();
  EasyModeCountOnce(0, NoCounts(), boxes, LEVEL, 7);
  ASSERT_EQ(1, EasyModeCountOnce(0, &counts, boxes, LEVEL, 7));
}

UTEST(easymode, an_object_that_isnt_a_box_counts_every_time_in_easy_mode) {
  easy_mode_boxes *boxes;

  boxes = NoBoxes();
  EasyModeCountOnce(1, NoCounts(), boxes, LEVEL, 7);
  ASSERT_EQ(1, EasyModeCountOnce(1, &counts, boxes, LEVEL, 7));
}

UTEST(easymode, a_box_of_another_level_than_the_counts_counts_every_time) {
  easy_mode_boxes *boxes;

  boxes = NoBoxes();
  EasyModeSeeEntity(boxes, LEVEL + 1, 7, EASY_MODE_BOX_TYPE, 0);
  EasyModeCountOnce(1, NoCounts(), boxes, LEVEL + 1, 7);
  ASSERT_EQ(1, EasyModeCountOnce(1, &counts, boxes, LEVEL + 1, 7));
}

UTEST(easymode, a_spawn_id_past_the_count_counts_every_time) {
  easy_mode_boxes *boxes;

  boxes = BoxSeven();
  EasyModeSeeEntity(boxes, LEVEL + 1, 0, EASY_MODE_BOX_TYPE, 0);
  EasyModeCountOnce(1, NoCounts(), boxes, LEVEL, EASY_MODE_SPAWN_COUNT);
  ASSERT_EQ(1, EasyModeCountOnce(1, &counts, boxes, LEVEL, EASY_MODE_SPAWN_COUNT));
}

UTEST(easymode, a_new_level_forgets_the_boxes_counted) {
  easy_mode_boxes *boxes;

  boxes = BoxSeven();
  EasyModeSeeEntity(boxes, LEVEL + 1, 7, EASY_MODE_BOX_TYPE, 0);
  EasyModeCountOnce(1, NoCounts(), boxes, LEVEL, 7);
  EasyModeForgetCounts(&counts, LEVEL + 1);
  ASSERT_EQ(1, EasyModeCountOnce(1, &counts, boxes, LEVEL + 1, 7));
}

UTEST(easymode, a_box_broken_at_the_respawn_point_doesnt_count_again_in_easy_mode) {
  easy_mode_boxes *boxes;

  boxes = BoxSeven();
  ASSERT_EQ(0, EasyModeCountOnce(1, CountsFromSeven(boxes, EASY_MODE_BROKEN_BIT), boxes, LEVEL, 7));
}

UTEST(easymode, a_checkpoint_hit_at_the_respawn_point_doesnt_count_again_in_easy_mode) {
  easy_mode_boxes *boxes;

  boxes = CheckpointSeven();
  ASSERT_EQ(0, EasyModeCountOnce(1, CountsFromSeven(boxes, EASY_MODE_HIT_BIT), boxes, LEVEL, 7));
}

/* the game gives the hit bit to a box whose pickup it remembers from an earlier visit */
UTEST(easymode, a_remembered_box_whole_at_the_respawn_point_counts_in_easy_mode) {
  easy_mode_boxes *boxes;

  boxes = BoxSeven();
  ASSERT_EQ(1, EasyModeCountOnce(1, CountsFromSeven(boxes, EASY_MODE_HIT_BIT), boxes, LEVEL, 7));
}

UTEST(easymode, a_box_whole_at_the_respawn_point_counts_again_in_easy_mode) {
  easy_mode_boxes *boxes;

  boxes = BoxSeven();
  EasyModeCountOnce(1, NoCounts(), boxes, LEVEL, 7);
  ASSERT_EQ(1, EasyModeCountOnce(1, RestartFromSeven(boxes, LEVEL, EASY_MODE_FILL_BIT), boxes, LEVEL, 7));
}

UTEST(easymode, a_box_of_the_last_level_counts_once_in_easy_mode) {
  easy_mode_boxes *boxes;

  boxes = NoBoxes();
  EasyModeSeeEntity(boxes, EASY_MODE_LID_COUNT - 1, 7, EASY_MODE_BOX_TYPE, 0);
  EasyModeForgetCounts(&counts, EASY_MODE_LID_COUNT - 1);
  EasyModeCountOnce(1, &counts, boxes, EASY_MODE_LID_COUNT - 1, 7);
  ASSERT_EQ(0, EasyModeCountOnce(1, &counts, boxes, EASY_MODE_LID_COUNT - 1, 7));
}

UTEST(easymode, a_spawn_of_a_level_past_the_count_counts_every_time) {
  NoBoxes();
  noted.after[7] = EASY_MODE_BOX;
  EasyModeForgetCounts(&counts, EASY_MODE_LID_COUNT);
  EasyModeCountOnce(1, &counts, &noted.boxes, EASY_MODE_LID_COUNT, 7);
  ASSERT_EQ(1, EasyModeCountOnce(1, &counts, &noted.boxes, EASY_MODE_LID_COUNT, 7));
}

UTEST(easymode, a_box_broken_at_the_last_levels_respawn_point_doesnt_count_again_in_easy_mode) {
  easy_mode_boxes *boxes;

  boxes = NoBoxes();
  EasyModeSeeEntity(boxes, EASY_MODE_LID_COUNT - 1, 7, EASY_MODE_BOX_TYPE, 0);
  RestartFromSeven(boxes, EASY_MODE_LID_COUNT - 1, EASY_MODE_BROKEN_BIT);
  ASSERT_EQ(0, EasyModeCountOnce(1, &counts, boxes, EASY_MODE_LID_COUNT - 1, 7));
}

UTEST(easymode, a_restart_for_a_level_past_the_count_notes_no_box_counted) {
  NoBoxes();
  noted.after[7] = EASY_MODE_BOX;
  RestartFromSeven(&noted.boxes, EASY_MODE_LID_COUNT, EASY_MODE_BROKEN_BIT);
  ASSERT_EQ(0, counts.counted[7]);
}
