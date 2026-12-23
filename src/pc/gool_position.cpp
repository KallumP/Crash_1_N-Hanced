#include "gool_position.h"

static const vec missing_position = { { 0, 0, 0 } };

vec GoolObjectPosition(const gool_object *obj) {
  if (!obj) { return missing_position; }
  return obj->trans;
}

vec GoolOperandPosition(const uint32_t *operand) {
  if (!operand) { return missing_position; }
  return *reinterpret_cast<const vec*>(operand);
}
