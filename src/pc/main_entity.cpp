#include "main_entity.h"

#define MAIN_GROUP         3
#define MAIN_ID_MIN        1
#define MAIN_ID_MAX        4
#define TYPE_CRASH         0
#define TYPE_FLAT_MAP      0x2C /* the title level's 2D maps */
#define TYPE_OPTIONS_ROW   0x30

int EntityIsMain(const zone_entity *entity) {
  if (entity->group != MAIN_GROUP) { return 0; }
  if (entity->type == TYPE_CRASH) { return 1; }
  if (entity->id >= MAIN_ID_MIN && entity->id <= MAIN_ID_MAX) { return 1; }
  if (entity->type != TYPE_FLAT_MAP && entity->type != TYPE_OPTIONS_ROW) { return 0; }
  return entity->subtype == 0;
}
