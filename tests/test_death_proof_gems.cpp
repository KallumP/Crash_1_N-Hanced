#include <string.h>
#include "utest.h"
#include "pc/death_proof_gems.h"
#include "gool.h"

#define OTHER_EXEC_EID 0x4c5366cd /* CardC */
#define LEVEL          9          /* N. Sanity Beach */
#define OTHER_TYPE     0x3        /* an entity that isn't a box */

/* a level's spawns past the noted boxes, to see nothing is written there */
static struct {
  death_proof_boxes boxes;
  uint8_t after[DEATH_PROOF_SPAWN_COUNT];
} noted;

static death_proof_boxes *NoBoxes() {
  memset(&noted, 0, sizeof(noted));
  return &noted.boxes;
}

static death_proof_boxes *BoxSeven() {
  death_proof_boxes *boxes;

  boxes = NoBoxes();
  DeathProofGemsSeeEntity(boxes, LEVEL, 7, GOOL_BOX_TYPE, 0);
  return boxes;
}

/* spawn id 7's bits after a respawn in lid that left it with before, when the respawn point saved it with saved */
static uint32_t KeptSevenIn(uint32_t lid, int death_proof, death_proof_boxes *boxes, uint32_t before,
  uint32_t saved) {
  uint32_t spawns[DEATH_PROOF_SPAWN_COUNT] = { 0 }, saved_spawns[DEATH_PROOF_SPAWN_COUNT] = { 0 };

  spawns[7] = before;
  saved_spawns[7] = saved;
  DeathProofGemsKeepBoxes(death_proof, boxes, lid, spawns, saved_spawns);
  return spawns[7];
}

static uint32_t KeptSeven(int death_proof, death_proof_boxes *boxes, uint32_t before, uint32_t saved) {
  return KeptSevenIn(LEVEL, death_proof, boxes, before, saved);
}

UTEST(death_proof_gems, the_gem_check_sees_no_deaths_with_death_proof_gems) {
  ASSERT_EQ(0u, DeathProofGemsDeathsRead(1, GOOL_CRASH_EXEC_EID, 3 << 8));
}

UTEST(death_proof_gems, the_gem_check_sees_the_deaths_without_death_proof_gems) {
  ASSERT_EQ(3u << 8, DeathProofGemsDeathsRead(0, GOOL_CRASH_EXEC_EID, 3 << 8));
}

UTEST(death_proof_gems, another_object_sees_the_deaths_with_death_proof_gems) {
  ASSERT_EQ(3u << 8, DeathProofGemsDeathsRead(1, OTHER_EXEC_EID, 3 << 8));
}

UTEST(death_proof_gems, an_object_with_no_exec_sees_the_deaths_with_death_proof_gems) {
  ASSERT_EQ(3u << 8, DeathProofGemsDeathsRead(1, 0, 3 << 8));
}

UTEST(death_proof_gems, a_box_entity_is_noted_as_a_box) {
  ASSERT_EQ(DEATH_PROOF_BOX, BoxSeven()->kind[LEVEL][7]);
}

static death_proof_boxes *CheckpointSeven() {
  death_proof_boxes *boxes;

  boxes = NoBoxes();
  DeathProofGemsSeeEntity(boxes, LEVEL, 7, GOOL_BOX_TYPE, DEATH_PROOF_CHECKPOINT_SUBTYPE);
  return boxes;
}

UTEST(death_proof_gems, a_checkpoint_is_noted_as_a_checkpoint) {
  ASSERT_EQ(DEATH_PROOF_CHECKPOINT, CheckpointSeven()->kind[LEVEL][7]);
}

UTEST(death_proof_gems, another_entity_is_noted_as_not_a_box) {
  death_proof_boxes *boxes;

  boxes = BoxSeven();
  DeathProofGemsSeeEntity(boxes, LEVEL, 7, OTHER_TYPE, 0);
  ASSERT_EQ(DEATH_PROOF_NOT_A_BOX, boxes->kind[LEVEL][7]);
}

UTEST(death_proof_gems, a_box_in_one_level_isnt_noted_in_another) {
  ASSERT_EQ(DEATH_PROOF_NOT_A_BOX, BoxSeven()->kind[LEVEL + 1][7]);
}

UTEST(death_proof_gems, the_last_spawn_id_is_noted) {
  death_proof_boxes *boxes;

  boxes = NoBoxes();
  DeathProofGemsSeeEntity(boxes, LEVEL, DEATH_PROOF_SPAWN_COUNT - 1, GOOL_BOX_TYPE, 0);
  ASSERT_EQ(DEATH_PROOF_BOX, boxes->kind[LEVEL][DEATH_PROOF_SPAWN_COUNT - 1]);
}

UTEST(death_proof_gems, a_spawn_id_past_the_count_isnt_noted) {
  death_proof_boxes *boxes;

  boxes = NoBoxes();
  DeathProofGemsSeeEntity(boxes, LEVEL, DEATH_PROOF_SPAWN_COUNT, GOOL_BOX_TYPE, 0);
  ASSERT_EQ(DEATH_PROOF_NOT_A_BOX, boxes->kind[LEVEL + 1][0]);
}

UTEST(death_proof_gems, a_level_past_the_count_isnt_noted) {
  DeathProofGemsSeeEntity(NoBoxes(), DEATH_PROOF_LID_COUNT, 7, GOOL_BOX_TYPE, 0);
  ASSERT_EQ(0, noted.after[7]);
}

UTEST(death_proof_gems, a_box_broken_at_the_respawn_point_stays_broken_with_death_proof_gems) {
  ASSERT_EQ(static_cast<uint32_t>(DEATH_PROOF_BROKEN_BIT), KeptSeven(1, BoxSeven(), 0, DEATH_PROOF_BROKEN_BIT));
}

UTEST(death_proof_gems, a_box_filled_in_at_the_respawn_point_stays_filled_in_with_death_proof_gems) {
  ASSERT_EQ(static_cast<uint32_t>(DEATH_PROOF_FILL_BIT), KeptSeven(1, BoxSeven(), 0, DEATH_PROOF_FILL_BIT));
}

UTEST(death_proof_gems, a_box_whole_at_the_respawn_point_comes_back_with_death_proof_gems) {
  ASSERT_EQ(0u, KeptSeven(1, BoxSeven(), 0, 0));
}

UTEST(death_proof_gems, an_object_that_isnt_a_box_comes_back_with_death_proof_gems) {
  ASSERT_EQ(0u, KeptSeven(1, NoBoxes(), 0, DEATH_PROOF_BROKEN_BIT));
}

UTEST(death_proof_gems, keeping_a_box_leaves_its_other_bits) {
  ASSERT_EQ(0x1u | DEATH_PROOF_BROKEN_BIT, KeptSeven(1, BoxSeven(), 0x1, DEATH_PROOF_BROKEN_BIT));
}

UTEST(death_proof_gems, keeping_a_box_takes_no_hit_bit_from_the_respawn_point) {
  ASSERT_EQ(0u, KeptSeven(1, BoxSeven(), 0, DEATH_PROOF_HIT_BIT));
}

static death_proof_boxes *AkuAkuBoxSevenIn(uint32_t lid) {
  death_proof_boxes *boxes;

  boxes = NoBoxes();
  DeathProofGemsSeeEntity(boxes, lid, 7, GOOL_BOX_TYPE, DEATH_PROOF_AKU_AKU_SUBTYPE);
  return boxes;
}

static death_proof_boxes *AkuAkuBoxSeven() {
  return AkuAkuBoxSevenIn(LEVEL);
}

static uint32_t KeptAkuAkuBoxSevenIn(uint32_t lid) {
  return KeptSevenIn(lid, 1, AkuAkuBoxSevenIn(lid), 0, DEATH_PROOF_BROKEN_BIT);
}

UTEST(death_proof_gems, an_aku_aku_box_broken_at_the_respawn_point_comes_back_in_lights_out) {
  ASSERT_EQ(0u, KeptAkuAkuBoxSevenIn(LID_LIGHTSOUT));
}

UTEST(death_proof_gems, an_aku_aku_box_broken_at_the_respawn_point_comes_back_in_fumbling_in_the_dark) {
  ASSERT_EQ(0u, KeptAkuAkuBoxSevenIn(LID_FUMBLINGINTHEDARK));
}

UTEST(death_proof_gems, an_aku_aku_box_broken_at_the_respawn_point_stays_broken_in_a_lit_level) {
  ASSERT_EQ(static_cast<uint32_t>(DEATH_PROOF_BROKEN_BIT), KeptAkuAkuBoxSevenIn(LEVEL));
}

UTEST(death_proof_gems, a_box_broken_at_the_respawn_point_comes_back_without_death_proof_gems) {
  ASSERT_EQ(0u, KeptSeven(0, BoxSeven(), 0, DEATH_PROOF_BROKEN_BIT));
}

UTEST(death_proof_gems, a_level_past_the_count_keeps_no_boxes) {
  uint32_t spawns[DEATH_PROOF_SPAWN_COUNT] = { 0 }, saved_spawns[DEATH_PROOF_SPAWN_COUNT] = { 0 };

  NoBoxes();
  noted.after[7] = 1;
  saved_spawns[7] = DEATH_PROOF_BROKEN_BIT;
  DeathProofGemsKeepBoxes(1, &noted.boxes, DEATH_PROOF_LID_COUNT, spawns, saved_spawns);
  ASSERT_EQ(0u, spawns[7]);
}

static death_proof_counts counts;

static death_proof_counts *NoCounts() {
  memset(&counts, 0xff, sizeof(counts));
  DeathProofGemsForgetCounts(&counts, LEVEL);
  return &counts;
}

static death_proof_counts *RestartFromSeven(death_proof_boxes *boxes, uint32_t lid, uint32_t saved) {
  uint32_t saved_spawns[DEATH_PROOF_SPAWN_COUNT] = { 0 };

  saved_spawns[7] = saved;
  DeathProofGemsRestartCounts(&counts, boxes, lid, saved_spawns);
  return &counts;
}

static death_proof_counts *CountsFromSeven(death_proof_boxes *boxes, uint32_t saved) {
  NoCounts();
  return RestartFromSeven(boxes, LEVEL, saved);
}

UTEST(death_proof_gems, a_box_counts_the_first_time_with_death_proof_gems) {
  ASSERT_EQ(1, DeathProofGemsCountOnce(1, NoCounts(), BoxSeven(), LEVEL, 7));
}

UTEST(death_proof_gems, a_box_doesnt_count_again_with_death_proof_gems) {
  death_proof_boxes *boxes;

  boxes = BoxSeven();
  DeathProofGemsCountOnce(1, NoCounts(), boxes, LEVEL, 7);
  ASSERT_EQ(0, DeathProofGemsCountOnce(1, &counts, boxes, LEVEL, 7));
}

UTEST(death_proof_gems, a_box_counts_again_without_death_proof_gems) {
  death_proof_boxes *boxes;

  boxes = BoxSeven();
  DeathProofGemsCountOnce(0, NoCounts(), boxes, LEVEL, 7);
  ASSERT_EQ(1, DeathProofGemsCountOnce(0, &counts, boxes, LEVEL, 7));
}

UTEST(death_proof_gems, an_object_that_isnt_a_box_counts_every_time_with_death_proof_gems) {
  death_proof_boxes *boxes;

  boxes = NoBoxes();
  DeathProofGemsCountOnce(1, NoCounts(), boxes, LEVEL, 7);
  ASSERT_EQ(1, DeathProofGemsCountOnce(1, &counts, boxes, LEVEL, 7));
}

UTEST(death_proof_gems, a_box_of_another_level_than_the_counts_counts_every_time) {
  death_proof_boxes *boxes;

  boxes = NoBoxes();
  DeathProofGemsSeeEntity(boxes, LEVEL + 1, 7, GOOL_BOX_TYPE, 0);
  DeathProofGemsCountOnce(1, NoCounts(), boxes, LEVEL + 1, 7);
  ASSERT_EQ(1, DeathProofGemsCountOnce(1, &counts, boxes, LEVEL + 1, 7));
}

UTEST(death_proof_gems, a_spawn_id_past_the_count_counts_every_time) {
  death_proof_boxes *boxes;

  boxes = BoxSeven();
  DeathProofGemsSeeEntity(boxes, LEVEL + 1, 0, GOOL_BOX_TYPE, 0);
  DeathProofGemsCountOnce(1, NoCounts(), boxes, LEVEL, DEATH_PROOF_SPAWN_COUNT);
  ASSERT_EQ(1, DeathProofGemsCountOnce(1, &counts, boxes, LEVEL, DEATH_PROOF_SPAWN_COUNT));
}

UTEST(death_proof_gems, a_new_level_forgets_the_boxes_counted) {
  death_proof_boxes *boxes;

  boxes = BoxSeven();
  DeathProofGemsSeeEntity(boxes, LEVEL + 1, 7, GOOL_BOX_TYPE, 0);
  DeathProofGemsCountOnce(1, NoCounts(), boxes, LEVEL, 7);
  DeathProofGemsForgetCounts(&counts, LEVEL + 1);
  ASSERT_EQ(1, DeathProofGemsCountOnce(1, &counts, boxes, LEVEL + 1, 7));
}

UTEST(death_proof_gems, a_box_broken_at_the_respawn_point_doesnt_count_again_with_death_proof_gems) {
  death_proof_boxes *boxes;

  boxes = BoxSeven();
  ASSERT_EQ(0, DeathProofGemsCountOnce(1, CountsFromSeven(boxes, DEATH_PROOF_BROKEN_BIT), boxes, LEVEL, 7));
}

UTEST(death_proof_gems, an_aku_aku_box_broken_at_the_respawn_point_doesnt_count_again_with_death_proof_gems) {
  death_proof_boxes *boxes;

  boxes = AkuAkuBoxSeven();
  ASSERT_EQ(0, DeathProofGemsCountOnce(1, CountsFromSeven(boxes, DEATH_PROOF_BROKEN_BIT), boxes, LEVEL, 7));
}

UTEST(death_proof_gems, a_checkpoint_hit_at_the_respawn_point_doesnt_count_again_with_death_proof_gems) {
  death_proof_boxes *boxes;

  boxes = CheckpointSeven();
  ASSERT_EQ(0, DeathProofGemsCountOnce(1, CountsFromSeven(boxes, DEATH_PROOF_HIT_BIT), boxes, LEVEL, 7));
}

/* the game gives the hit bit to a box whose pickup it remembers from an earlier visit */
UTEST(death_proof_gems, a_remembered_box_whole_at_the_respawn_point_counts_with_death_proof_gems) {
  death_proof_boxes *boxes;

  boxes = BoxSeven();
  ASSERT_EQ(1, DeathProofGemsCountOnce(1, CountsFromSeven(boxes, DEATH_PROOF_HIT_BIT), boxes, LEVEL, 7));
}

UTEST(death_proof_gems, a_box_whole_at_the_respawn_point_counts_again_with_death_proof_gems) {
  death_proof_boxes *boxes;

  boxes = BoxSeven();
  DeathProofGemsCountOnce(1, NoCounts(), boxes, LEVEL, 7);
  ASSERT_EQ(1, DeathProofGemsCountOnce(1, RestartFromSeven(boxes, LEVEL, DEATH_PROOF_FILL_BIT), boxes, LEVEL, 7));
}

UTEST(death_proof_gems, a_box_of_the_last_level_counts_once_with_death_proof_gems) {
  death_proof_boxes *boxes;

  boxes = NoBoxes();
  DeathProofGemsSeeEntity(boxes, DEATH_PROOF_LID_COUNT - 1, 7, GOOL_BOX_TYPE, 0);
  DeathProofGemsForgetCounts(&counts, DEATH_PROOF_LID_COUNT - 1);
  DeathProofGemsCountOnce(1, &counts, boxes, DEATH_PROOF_LID_COUNT - 1, 7);
  ASSERT_EQ(0, DeathProofGemsCountOnce(1, &counts, boxes, DEATH_PROOF_LID_COUNT - 1, 7));
}

UTEST(death_proof_gems, a_spawn_of_a_level_past_the_count_counts_every_time) {
  NoBoxes();
  noted.after[7] = DEATH_PROOF_BOX;
  DeathProofGemsForgetCounts(&counts, DEATH_PROOF_LID_COUNT);
  DeathProofGemsCountOnce(1, &counts, &noted.boxes, DEATH_PROOF_LID_COUNT, 7);
  ASSERT_EQ(1, DeathProofGemsCountOnce(1, &counts, &noted.boxes, DEATH_PROOF_LID_COUNT, 7));
}

UTEST(death_proof_gems, a_box_broken_at_the_last_levels_respawn_point_doesnt_count_again_with_death_proof_gems) {
  death_proof_boxes *boxes;

  boxes = NoBoxes();
  DeathProofGemsSeeEntity(boxes, DEATH_PROOF_LID_COUNT - 1, 7, GOOL_BOX_TYPE, 0);
  RestartFromSeven(boxes, DEATH_PROOF_LID_COUNT - 1, DEATH_PROOF_BROKEN_BIT);
  ASSERT_EQ(0, DeathProofGemsCountOnce(1, &counts, boxes, DEATH_PROOF_LID_COUNT - 1, 7));
}

UTEST(death_proof_gems, a_restart_for_a_level_past_the_count_notes_no_box_counted) {
  NoBoxes();
  noted.after[7] = DEATH_PROOF_BOX;
  RestartFromSeven(&noted.boxes, DEATH_PROOF_LID_COUNT, DEATH_PROOF_BROKEN_BIT);
  ASSERT_EQ(0, counts.counted[7]);
}
