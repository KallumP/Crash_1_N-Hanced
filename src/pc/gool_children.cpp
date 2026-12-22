#include "gool_children.h"

static int RunsExec(gool_object *obj, eid_t exec_eid) {
  return obj->global && obj->global->eid == exec_eid;
}

gool_object *GoolChildRunning(gool_object *parent, eid_t exec_eid) {
  gool_object *child;

  for (child=parent->children;child;child=child->sibling) {
    if (RunsExec(child, exec_eid)) { return child; }
  }
  return 0;
}
