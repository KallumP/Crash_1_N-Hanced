#include <string.h>
#include "utest.h"
#include "pc/sequel_model.h"

#define INFO_SIZE 0x50
#define POLYS_MAX 16
#define END 0xFFFFFFFFu
#define KEY_NONE 0x57

/* a model entry as a level's pages hold it: its items' offsets from its start, then its items */
static struct {
  uint8_t head[sizeof(entry) + 7*sizeof(uint32_t)];
  uint8_t info[INFO_SIZE];
  uint32_t polys[POLYS_MAX];
  uint8_t colours[4*4];
  uint8_t textures[3*SEQUEL_TEXTURE_SIZE];
  int32_t animated[2];
  uint32_t positions[3];
} m;

static void Put32(uint8_t *at, uint32_t value) {
  memcpy(at, &value, 4);
}

static uint32_t OffsetOf(const void *at) {
  return (uint32_t)((const uint8_t*)at - m.head);
}

static entry *Model(int poly_count, int item_count) {
  entry *en;

  memset(&m, 0, sizeof(m));
  en = (entry*)m.head;
  en->magic = MAGIC_ENTRY;
  en->type = SEQUEL_MODEL_TYPE;
  en->item_count = item_count;
  en->item_offsets[0] = OffsetOf(m.info);
  en->item_offsets[1] = OffsetOf(m.polys);
  en->item_offsets[2] = OffsetOf(&m.polys[poly_count]);
  Put32(m.info + 0x2C, poly_count);
  return en;
}

/* its counts, and its other items laid out end to end after its triangles */
static entry *Laid(entry *en, int colours, int textures, int animated, int positions) {
  Put32(m.info + 0x3C, colours);
  Put32(m.info + 0x34, textures);
  Put32(m.info + 0x48, animated);
  Put32(m.info + 0x38, positions + 2);
  Put32(m.info + 0x4C, 2);
  en->item_offsets[3] = en->item_offsets[2] + 4*colours;
  en->item_offsets[4] = en->item_offsets[3] + SEQUEL_TEXTURE_SIZE*textures;
  en->item_offsets[5] = en->item_offsets[4] + 4*animated;
  en->item_offsets[6] = en->item_offsets[5] + 4*positions;
  return en;
}

static int Read(entry *en, sequel_model *model) {
  return SequelReadModel(en, sizeof(m), model);
}

UTEST(sequel_model, a_model_whose_items_run_past_its_room_isnt_read) {
  sequel_model model;
  entry *en;

  en = Laid(Model(1, 5), 1000, 0, 0, 0); /* its colours' item 4000 bytes long, past the end of m */
  ASSERT_EQ(0, Read(en, &model));
}

UTEST(sequel_model, a_model_of_five_items_is_read_uncompressed) {
  sequel_model model;

  ASSERT_EQ(1, Read(Laid(Model(1, 5), 0, 0, 0, 0), &model));
  ASSERT_TRUE(model.positions == 0);
}

UTEST(sequel_model, a_model_of_six_items_is_read_with_its_frames_compression) {
  sequel_model model;

  ASSERT_EQ(1, Read(Laid(Model(1, 6), 0, 0, 0, 3), &model));
  ASSERT_EQ(3, model.position_count);
  ASSERT_EQ(3, model.vertex_count);
  ASSERT_EQ(2, model.special_count);
}

UTEST(sequel_model, a_models_scale_and_texture_pages_are_in_its_first_item) {
  sequel_model model;
  entry *en;

  en = Laid(Model(1, 5), 0, 0, 0, 0);
  Put32(m.info, 3000); Put32(m.info + 4, 3100); Put32(m.info + 8, 3200);
  Put32(m.info + 0x40, 2);
  Put32(m.info + 0xC, NSStringToEID((char*)"Si1aT"));
  Put32(m.info + 0x10, NSStringToEID((char*)"Si1bT"));
  Read(en, &model);
  ASSERT_EQ(3000, model.scale[0]);
  ASSERT_EQ(3100, model.scale[1]);
  ASSERT_EQ(3200, model.scale[2]);
  ASSERT_EQ(2, model.page_count);
  ASSERT_EQ(NSStringToEID((char*)"Si1bT"), model.pages[1]);
}

UTEST(sequel_model, a_model_of_too_many_texture_pages_isnt_read) {
  sequel_model model;
  entry *en;

  en = Laid(Model(1, 5), 0, 0, 0, 0);
  Put32(m.info + 0x40, SEQUEL_MODEL_PAGES_MAX + 1);
  ASSERT_EQ(0, Read(en, &model));
}

UTEST(sequel_model, a_model_of_as_many_texture_pages_as_are_held_is_read) {
  sequel_model model;
  entry *en;

  en = Laid(Model(1, 5), 0, 0, 0, 0);
  Put32(m.info + 0x40, SEQUEL_MODEL_PAGES_MAX);
  ASSERT_EQ(1, Read(en, &model));
}

UTEST(sequel_model, a_model_of_a_negative_texture_page_count_isnt_read) {
  sequel_model model;
  entry *en;

  en = Laid(Model(1, 5), 0, 0, 0, 0);
  Put32(m.info + 0x40, (uint32_t)-1);
  ASSERT_EQ(0, Read(en, &model));
}

UTEST(sequel_model, a_model_of_another_item_count_isnt_read) {
  sequel_model model;

  ASSERT_EQ(0, Read(Laid(Model(1, 4), 0, 0, 0, 0), &model));
}

UTEST(sequel_model, a_model_whose_counts_dont_fit_its_items_isnt_read) {
  sequel_model model;
  entry *en;

  en = Laid(Model(1, 5), 2, 0, 0, 0);
  Put32(m.info + 0x3C, 3);
  ASSERT_EQ(0, Read(en, &model));
}

UTEST(sequel_model, a_model_whose_first_item_is_short_isnt_read) {
  sequel_model model;
  entry *en;

  en = Laid(Model(1, 5), 0, 0, 0, 0);
  en->item_offsets[1] = en->item_offsets[0] + INFO_SIZE - 4;
  ASSERT_EQ(0, Read(en, &model));
}
