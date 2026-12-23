#include "utest.h"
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
