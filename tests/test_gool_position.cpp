#include "utest.h"
#include "pc/coop.h"
#include "pc/gool_position.h"

static const vec somewhere = { { 1433088, 562176, 23756032 } };

UTEST(gool_position, an_objects_position_is_where_it_is) {
  static gool_object gunman;
  vec position;

  gunman.trans = somewhere;
  position = GoolObjectPosition(&gunman);
  ASSERT_EQ(somewhere.x, position.x);
  ASSERT_EQ(somewhere.y, position.y);
  ASSERT_EQ(somewhere.z, position.z);
}

UTEST(gool_position, a_missing_objects_position_is_zero) {
  vec position;

  position = GoolObjectPosition(0);
  ASSERT_EQ(0, position.x);
  ASSERT_EQ(0, position.y);
  ASSERT_EQ(0, position.z);
}

UTEST(gool_position, an_operands_position_is_the_one_it_refers_to) {
  vec referred, position;

  referred = somewhere;
  position = GoolOperandPosition(reinterpret_cast<uint32_t*>(&referred));
  ASSERT_EQ(somewhere.x, position.x);
  ASSERT_EQ(somewhere.y, position.y);
  ASSERT_EQ(somewhere.z, position.z);
}

UTEST(gool_position, an_operand_that_refers_to_nothing_is_at_zero) {
  vec position;

  position = GoolOperandPosition(0);
  ASSERT_EQ(0, position.x);
  ASSERT_EQ(0, position.y);
  ASSERT_EQ(0, position.z);
}

UTEST(gool_position, a_player_links_position_is_where_the_linked_object_is) {
  static gool_object gunman, target;

  target.trans = somewhere;
  gunman.player = &target;
  ASSERT_EQ(somewhere.z, GoolPlayerLinkPosition(&gunman).z);
}

UTEST(gool_position, a_missing_player_links_position_is_the_nearest_players) {
  static gool_object gunman, slots[GOOL_PLAYER_COUNT];

  players[COOP_PLAYER_ONE] = &slots[COOP_PLAYER_ONE];
  players[COOP_PLAYER_TWO] = &slots[COOP_PLAYER_TWO];
  slots[COOP_PLAYER_TWO].handle.type = GOOL_OBJECT_HANDLE_TYPE;
  slots[COOP_PLAYER_TWO].trans = somewhere;
  ASSERT_EQ(somewhere.z, GoolPlayerLinkPosition(&gunman).z);
}
