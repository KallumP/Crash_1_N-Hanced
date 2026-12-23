#ifndef _PC_GOOL_OBJECT_KIND_H_
#define _PC_GOOL_OBJECT_KIND_H_

#include "gool.h"

/* a slot in objects holds an object, not a free or half made one */
static inline int GoolObjectIsLive(const gool_object *obj) {
  return obj->handle.type == GOOL_OBJECT_HANDLE_TYPE && obj->global;
}

static inline gool_header *GoolObjectHeader(const gool_object *obj) {
  return reinterpret_cast<gool_header*>(obj->global->items[0]);
}

#endif /* _PC_GOOL_OBJECT_KIND_H_ */
