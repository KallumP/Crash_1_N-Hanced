#include "gool_position.h"
#include "coop.h"

static const vec missing_position = { { 0, 0, 0 } };

vec GoolObjectPosition(const gool_object *obj) {
  if (!obj) { return missing_position; }
  return obj->trans;
}

vec GoolOperandPosition(const uint32_t *operand) {
  if (!operand) { return missing_position; }
  return *reinterpret_cast<const vec*>(operand);
}

/* a spun enemy flies directly away from its player link */
vec GoolPlayerLinkPosition(gool_object *obj) {
  if (obj->player) { return obj->player->trans; }
  return CoopNearestPlayer(&obj->trans)->trans;
}
