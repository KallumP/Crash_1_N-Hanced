#include "utest.h"
#include "pc/saveanywhere.h"

#define OTHER_EXEC_EID 0x4e938ccd /* DispC: the hud */
#define OTHER_SUBTYPE  8          /* one of the level end screen's own children */

/* objects are big (their registers), so not on the stack */
static gool_object obj;
static entry exec;

static void MakeObject(eid_t exec_eid, int subtype, uint32_t state) {
  memset(&obj, 0, sizeof(obj));
  memset(&exec, 0, sizeof(exec));
  exec.eid = exec_eid;
  obj.global = &exec;
  obj.subtype = subtype;
  obj.state = state;
}

UTEST(saveanywhere, after_the_box_tally_the_level_end_screen_opens_the_save_screen) {
  MakeObject(LEVEL_END_EXEC_EID, LEVEL_END_SCREEN_SUBTYPE, LEVEL_END_BOX_TALLY_STATE);
  ASSERT_EQ(LEVEL_END_SAVE_STATE, (int)SaveAnywhereNextState(1, &obj, LEVEL_END_TO_MAP_STATE));
}

UTEST(saveanywhere, without_save_anywhere_the_box_tally_goes_to_the_map) {
  MakeObject(LEVEL_END_EXEC_EID, LEVEL_END_SCREEN_SUBTYPE, LEVEL_END_BOX_TALLY_STATE);
  ASSERT_EQ(LEVEL_END_TO_MAP_STATE, (int)SaveAnywhereNextState(0, &obj, LEVEL_END_TO_MAP_STATE));
}

UTEST(saveanywhere, another_execs_state_change_is_left_alone) {
  MakeObject(OTHER_EXEC_EID, LEVEL_END_SCREEN_SUBTYPE, LEVEL_END_BOX_TALLY_STATE);
  ASSERT_EQ(LEVEL_END_TO_MAP_STATE, (int)SaveAnywhereNextState(1, &obj, LEVEL_END_TO_MAP_STATE));
}

UTEST(saveanywhere, a_level_end_child_objects_state_change_is_left_alone) {
  MakeObject(LEVEL_END_EXEC_EID, OTHER_SUBTYPE, LEVEL_END_BOX_TALLY_STATE);
  ASSERT_EQ(LEVEL_END_TO_MAP_STATE, (int)SaveAnywhereNextState(1, &obj, LEVEL_END_TO_MAP_STATE));
}

UTEST(saveanywhere, going_to_the_map_from_another_state_is_left_alone) {
  MakeObject(LEVEL_END_EXEC_EID, LEVEL_END_SCREEN_SUBTYPE, LEVEL_END_SAVE_STATE);
  ASSERT_EQ(LEVEL_END_TO_MAP_STATE, (int)SaveAnywhereNextState(1, &obj, LEVEL_END_TO_MAP_STATE));
}
