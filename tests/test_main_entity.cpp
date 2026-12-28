#include "utest.h"
#include "pc/main_entity.h"

#define SPAWNED_GROUP 3
#define FLAT_MAP      0x2C
#define OPTIONS_ROW   0x30
#define BOX           0x22

static zone_entity Entity(int type, int subtype, int id) {
  zone_entity entity = {};

  entity.group = SPAWNED_GROUP;
  entity.type = type;
  entity.subtype = subtype;
  entity.id = id;
  return entity;
}

UTEST(main_entity, crash_is_main_whatever_his_id) {
  zone_entity crash = Entity(0, 0, 40);

  ASSERT_TRUE(EntityIsMain(&crash));
}

UTEST(main_entity, an_entity_in_another_group_is_not_main) {
  zone_entity crash = Entity(0, 0, 1);

  crash.group = SPAWNED_GROUP + 1;
  ASSERT_FALSE(EntityIsMain(&crash));
}

UTEST(main_entity, an_entity_with_id_0_is_not_main) {
  zone_entity box = Entity(BOX, 0, 0);

  ASSERT_FALSE(EntityIsMain(&box));
}

UTEST(main_entity, ids_1_to_4_are_main) {
  int id;

  for (id=1;id<=4;id++) {
    zone_entity box = Entity(BOX, 5, id);
    ASSERT_TRUE(EntityIsMain(&box));
  }
}

UTEST(main_entity, an_entity_with_id_5_is_not_main) {
  zone_entity box = Entity(BOX, 0, 5);

  ASSERT_FALSE(EntityIsMain(&box));
}

UTEST(main_entity, a_flat_maps_first_subtype_is_main) {
  zone_entity map_crash = Entity(FLAT_MAP, 0, 59);

  ASSERT_TRUE(EntityIsMain(&map_crash));
}

UTEST(main_entity, a_flat_maps_other_subtypes_are_not_main) {
  zone_entity stop = Entity(FLAT_MAP, 1, 48);

  ASSERT_FALSE(EntityIsMain(&stop));
}

UTEST(main_entity, the_options_pages_first_row_is_main) {
  zone_entity effects_volume = Entity(OPTIONS_ROW, 0, 12);

  ASSERT_TRUE(EntityIsMain(&effects_volume));
}

UTEST(main_entity, the_options_pages_other_rows_are_not_main) {
  zone_entity music_volume = Entity(OPTIONS_ROW, 1, 10);

  ASSERT_FALSE(EntityIsMain(&music_volume));
}
