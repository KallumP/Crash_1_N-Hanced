#include "utest.h"
#include "globals.h"
#include "pc/gemless_saving.h"
#include "test_gool_object.h"

#define OTHER_SUBTYPE 8 /* one of the level end screen's own children */

static int no_skip;

static void MakeObjectInState(eid_t exec_eid, int subtype, uint32_t state) {
  MakeObject(exec_eid, subtype);
  obj.state = state;
}

UTEST(gemless_saving, after_the_box_tally_the_level_end_screen_waits_to_open_the_save_screen) {
  MakeObjectInState(LEVELEND_EXEC_EID, LEVELEND_SCREEN_SUBTYPE, LEVELEND_BOX_TALLY_STATE);
  ASSERT_EQ(LEVELEND_CONTINUE_STATE,
    (int)GemlessSavingLevelEndState(1, &no_skip, &obj, LEVELEND_TO_MAP_STATE));
}

UTEST(gemless_saving, without_gemless_saving_the_box_tally_goes_to_the_map) {
  MakeObjectInState(LEVELEND_EXEC_EID, LEVELEND_SCREEN_SUBTYPE, LEVELEND_BOX_TALLY_STATE);
  ASSERT_EQ(LEVELEND_TO_MAP_STATE,
    (int)GemlessSavingLevelEndState(0, &no_skip, &obj, LEVELEND_TO_MAP_STATE));
}

UTEST(gemless_saving, another_execs_state_change_is_left_alone) {
  MakeObjectInState(OTHER_EXEC_EID, LEVELEND_SCREEN_SUBTYPE, LEVELEND_BOX_TALLY_STATE);
  ASSERT_EQ(LEVELEND_TO_MAP_STATE,
    (int)GemlessSavingLevelEndState(1, &no_skip, &obj, LEVELEND_TO_MAP_STATE));
}

UTEST(gemless_saving, a_level_end_child_objects_state_change_is_left_alone) {
  MakeObjectInState(LEVELEND_EXEC_EID, OTHER_SUBTYPE, LEVELEND_BOX_TALLY_STATE);
  ASSERT_EQ(LEVELEND_TO_MAP_STATE,
    (int)GemlessSavingLevelEndState(1, &no_skip, &obj, LEVELEND_TO_MAP_STATE));
}

UTEST(gemless_saving, the_continue_prompt_opens_the_save_screen) {
  MakeObjectInState(LEVELEND_EXEC_EID, LEVELEND_SCREEN_SUBTYPE, LEVELEND_CONTINUE_STATE);
  ASSERT_EQ(LEVELEND_SAVE_SCREEN_STATE,
    (int)GemlessSavingLevelEndState(1, &no_skip, &obj, LEVELEND_SAVE_SCREEN_STATE));
}

UTEST(gemless_saving, the_box_tally_going_anywhere_but_the_map_is_left_alone) {
  MakeObjectInState(LEVELEND_EXEC_EID, LEVELEND_SCREEN_SUBTYPE, LEVELEND_BOX_TALLY_STATE);
  ASSERT_EQ(LEVELEND_BOX_TALLY_STATE,
    (int)GemlessSavingLevelEndState(1, &no_skip, &obj, LEVELEND_BOX_TALLY_STATE));
}

#define LEFTOVER_STATE 32 /* a new object's state is whatever its slot last held */

UTEST(gemless_saving, after_a_redirect_the_level_end_screen_starts_in_its_save_screen) {
  int skip = 1;

  MakeObjectInState(LEVELEND_EXEC_EID, LEVELEND_SCREEN_SUBTYPE, LEFTOVER_STATE);
  ASSERT_EQ(LEVELEND_SAVE_SCREEN_STATE,
    (int)GemlessSavingLevelEndState(1, &skip, &obj, LEVELEND_START_STATE));
}

UTEST(gemless_saving, after_a_redirect_only_the_first_level_end_screen_starts_in_its_save_screen) {
  int skip = 1;

  MakeObjectInState(LEVELEND_EXEC_EID, LEVELEND_SCREEN_SUBTYPE, LEFTOVER_STATE);
  GemlessSavingLevelEndState(1, &skip, &obj, LEVELEND_START_STATE);
  MakeObjectInState(LEVELEND_EXEC_EID, LEVELEND_SCREEN_SUBTYPE, LEFTOVER_STATE);
  ASSERT_EQ(LEVELEND_START_STATE,
    (int)GemlessSavingLevelEndState(1, &skip, &obj, LEVELEND_START_STATE));
}

UTEST(gemless_saving, an_ordinary_level_end_screen_starts_in_its_start_state) {
  MakeObjectInState(LEVELEND_EXEC_EID, LEVELEND_SCREEN_SUBTYPE, LEFTOVER_STATE);
  ASSERT_EQ(LEVELEND_START_STATE,
    (int)GemlessSavingLevelEndState(1, &no_skip, &obj, LEVELEND_START_STATE));
}

UTEST(gemless_saving, an_ordinary_level_end_screen_counts_the_boxes) {
  MakeObjectInState(LEVELEND_EXEC_EID, LEVELEND_SCREEN_SUBTYPE, LEVELEND_START_STATE);
  ASSERT_EQ(LEVELEND_BOX_TALLY_STATE,
    (int)GemlessSavingLevelEndState(1, &no_skip, &obj, LEVELEND_BOX_TALLY_STATE));
}

UTEST(gemless_saving, finishing_a_level_straight_to_the_map_opens_the_level_end_screen) {
  MakeObjectInState(GOOL_CRASH_EXEC_EID, 0, 0);
  ASSERT_TRUE(ShouldOpenLevelEndScreen(1, 0, &obj, LID_TITLE, GAME_STATE_CONTINUE));
}

UTEST(gemless_saving, without_gemless_saving_finishing_a_level_goes_straight_to_the_map) {
  MakeObjectInState(GOOL_CRASH_EXEC_EID, 0, 0);
  ASSERT_FALSE(ShouldOpenLevelEndScreen(0, 0, &obj, LID_TITLE, GAME_STATE_CONTINUE));
}

UTEST(gemless_saving, another_object_changing_level_to_the_map_is_left_alone) {
  MakeObjectInState(OTHER_EXEC_EID, 0, 0);
  ASSERT_FALSE(ShouldOpenLevelEndScreen(1, 0, &obj, LID_TITLE, GAME_STATE_CONTINUE));
}

UTEST(gemless_saving, crash_going_to_the_map_without_finishing_the_level_is_left_alone) {
  MakeObjectInState(GOOL_CRASH_EXEC_EID, 0, 0);
  ASSERT_FALSE(ShouldOpenLevelEndScreen(1, 0, &obj, LID_TITLE, GAME_STATE_GAMEOVER));
}

UTEST(gemless_saving, crash_going_to_a_level_other_than_the_map_is_left_alone) {
  MakeObjectInState(GOOL_CRASH_EXEC_EID, 0, 0);
  ASSERT_FALSE(ShouldOpenLevelEndScreen(1, 0, &obj, LID_GAMEWIN, GAME_STATE_CONTINUE));
}

UTEST(gemless_saving, after_a_redirect_another_crash_going_to_the_map_keeps_it) {
  MakeObjectInState(GOOL_CRASH_EXEC_EID, 0, 0);
  ASSERT_TRUE(ShouldOpenLevelEndScreen(1, 1, &obj, LID_TITLE, GAME_STATE_NEW_GEM));
}

UTEST(gemless_saving, opening_the_save_screen_keeps_the_map_progress) {
  MakeObjectInState(LEVELEND_EXEC_EID, LEVELEND_SCREEN_SUBTYPE, LEVELEND_CONTINUE_STATE);
  ASSERT_TRUE(ShouldKeepMapProgress(1, &obj, LEVELEND_SAVE_SCREEN_STATE));
}

UTEST(gemless_saving, without_gemless_saving_the_save_screen_leaves_the_map_progress) {
  MakeObjectInState(LEVELEND_EXEC_EID, LEVELEND_SCREEN_SUBTYPE, LEVELEND_CONTINUE_STATE);
  ASSERT_FALSE(ShouldKeepMapProgress(0, &obj, LEVELEND_SAVE_SCREEN_STATE));
}

UTEST(gemless_saving, going_to_the_map_leaves_the_map_progress) {
  MakeObjectInState(LEVELEND_EXEC_EID, LEVELEND_SCREEN_SUBTYPE, LEVELEND_CONTINUE_STATE);
  ASSERT_FALSE(ShouldKeepMapProgress(1, &obj, LEVELEND_TO_MAP_STATE));
}

UTEST(gemless_saving, another_execs_state_change_leaves_the_map_progress) {
  MakeObjectInState(OTHER_EXEC_EID, LEVELEND_SCREEN_SUBTYPE, LEVELEND_CONTINUE_STATE);
  ASSERT_FALSE(ShouldKeepMapProgress(1, &obj, LEVELEND_SAVE_SCREEN_STATE));
}

#define LEVELS_SAVED 3
#define OTHER_BOX_SUBTYPE 0

UTEST(gemless_saving, a_tawna_token_box_reads_one_level_fewer_saved) {
  ASSERT_EQ(LEVELS_SAVED - 1, (int)GemlessSavingLevelCountRead(1, TAWNA_TOKEN_BOX_EXEC_EID,
    TAWNA_TOKEN_BOX_SUBTYPE, LEVELS_SAVED));
}

UTEST(gemless_saving, without_gemless_saving_a_tawna_token_box_reads_the_levels_saved) {
  ASSERT_EQ(LEVELS_SAVED, (int)GemlessSavingLevelCountRead(0, TAWNA_TOKEN_BOX_EXEC_EID,
    TAWNA_TOKEN_BOX_SUBTYPE, LEVELS_SAVED));
}

UTEST(gemless_saving, another_kind_of_box_reads_the_levels_saved) {
  ASSERT_EQ(LEVELS_SAVED, (int)GemlessSavingLevelCountRead(1, TAWNA_TOKEN_BOX_EXEC_EID,
    OTHER_BOX_SUBTYPE, LEVELS_SAVED));
}

UTEST(gemless_saving, another_exec_reads_the_levels_saved) {
  ASSERT_EQ(LEVELS_SAVED, (int)GemlessSavingLevelCountRead(1, OTHER_EXEC_EID,
    TAWNA_TOKEN_BOX_SUBTYPE, LEVELS_SAVED));
}

UTEST(gemless_saving, is_on_with_the_memory_card_in_the_games_own_levels) {
  ASSERT_TRUE(IsGemlessSavingOn(1, 1, 0, LID_UPSTREAM));
}

UTEST(gemless_saving, is_off_without_the_memory_card) {
  ASSERT_FALSE(IsGemlessSavingOn(0, 1, 0, LID_UPSTREAM));
}

UTEST(gemless_saving, is_off_in_a_demo) {
  ASSERT_FALSE(IsGemlessSavingOn(1, 1, 1, LID_UPSTREAM));
}

UTEST(gemless_saving, is_off_in_a_custom_level) {
  ASSERT_FALSE(IsGemlessSavingOn(1, 1, 0, LID_TEST));
}

UTEST(gemless_saving, on_the_level_end_screen_the_level_played_is_the_one_that_ended) {
  ASSERT_EQ(LID_UPSTREAM, (int)LevelPlayed(LID_LEVELEND, LID_UPSTREAM));
}

UTEST(gemless_saving, in_a_level_the_level_played_is_that_level) {
  ASSERT_EQ(LID_UPSTREAM, (int)LevelPlayed(LID_UPSTREAM, LID_TEST));
}
