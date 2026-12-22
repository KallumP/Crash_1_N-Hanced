#include <string.h>
#include "utest.h"
#include "pc/gool_children.h"

#define MASK_EXEC  GOOL_AKU_AKU_EXEC_EID
#define OTHER_EXEC GOOL_CRASH_EXEC_EID

/* a parent whose two children run first_exec and second_exec, in that order */
static void TwoChildren(gool_object *parent, gool_object *children, entry *programs,
  eid_t first_exec, eid_t second_exec) {
  memset(parent, 0, sizeof(gool_object));
  memset(children, 0, sizeof(gool_object) * 2);
  programs[0].eid = first_exec;
  programs[1].eid = second_exec;
  parent->children = &children[0];
  children[0].sibling = &children[1];
  children[0].global = &programs[0];
  children[1].global = &programs[1];
}

UTEST(gool_children, finds_the_child_running_the_exec) {
  gool_object parent, children[2];
  entry programs[2];

  TwoChildren(&parent, children, programs, OTHER_EXEC, MASK_EXEC);
  ASSERT_TRUE(&children[1] == GoolChildRunning(&parent, MASK_EXEC));
}

UTEST(gool_children, finds_none_when_no_child_runs_the_exec) {
  gool_object parent, children[2];
  entry programs[2];

  TwoChildren(&parent, children, programs, OTHER_EXEC, OTHER_EXEC);
  ASSERT_TRUE(0 == GoolChildRunning(&parent, MASK_EXEC));
}

UTEST(gool_children, finds_none_when_the_parent_has_no_children) {
  gool_object parent = { 0 };

  ASSERT_TRUE(0 == GoolChildRunning(&parent, MASK_EXEC));
}

UTEST(gool_children, skips_a_child_running_no_program) {
  gool_object parent, children[2];
  entry programs[2];

  TwoChildren(&parent, children, programs, MASK_EXEC, MASK_EXEC);
  children[0].global = 0;
  ASSERT_TRUE(&children[1] == GoolChildRunning(&parent, MASK_EXEC));
}
