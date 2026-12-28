#include "utest.h"
#include "pc/gool_link.h"

#define CURSOR_ROW_REGISTER 64

UTEST(gool_link, a_linked_objects_register_is_read) {
  static gool_object cursor;

  cursor.regs[CURSOR_ROW_REGISTER] = 0xB00;
  ASSERT_EQ(0xB00u, GoolLinkRegister(&cursor, CURSOR_ROW_REGISTER));
}

UTEST(gool_link, a_missing_links_register_is_zero) {
  ASSERT_EQ(0u, GoolLinkRegister(0, CURSOR_ROW_REGISTER));
}

UTEST(gool_link, a_linked_objects_register_is_set) {
  static gool_object cursor;

  GoolLinkSetRegister(&cursor, CURSOR_ROW_REGISTER, 0xB00);
  ASSERT_EQ(0xB00u, cursor.regs[CURSOR_ROW_REGISTER]);
}

UTEST(gool_link, setting_a_missing_links_register_does_nothing) {
  GoolLinkSetRegister(0, CURSOR_ROW_REGISTER, 0xB00);
}
