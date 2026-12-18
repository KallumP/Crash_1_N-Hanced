#ifndef _TEST_GOOL_OBJECT_H_
#define _TEST_GOOL_OBJECT_H_

#include <string.h>
#include "gool.h"

#define OTHER_EXEC_EID 0x4e938ccd /* DispC: the hud */

/* objects are big (their registers), so not on the stack */
static gool_object obj;
static entry exec;

static void MakeObject(eid_t exec_eid, int subtype) {
  memset(&obj, 0, sizeof(obj));
  memset(&exec, 0, sizeof(exec));
  exec.eid = exec_eid;
  obj.global = &exec;
  obj.handle.type = GOOL_OBJECT_HANDLE_TYPE;
  obj.subtype = subtype;
}

#endif /* _TEST_GOOL_OBJECT_H_ */
