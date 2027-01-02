#include "utest.h"
#include "pc/made_model.h"

static svtx_frame frame;
static tgeo_header header;
static tgeo_polygon polygons[1];

/* as the game does it */
static const entry *ModelOf(const svtx_frame *frame) {
  const nsd_pte *pte = reinterpret_cast<const nsd_pte*>(frame->tgeo);

  return pte ? pte->entry_ptr : 0;
}

static const entry *FoundModel() {
  static made_model model;

  MadeModelGiveTo(&frame, &model, &header, polygons);
  return ModelOf(&frame);
}

UTEST(made_model, a_frame_finds_its_header) {
  const entry *found = FoundModel();

  ASSERT_TRUE(found != 0);
  ASSERT_TRUE(found->items[0] == reinterpret_cast<uint8_t*>(&header));
}

UTEST(made_model, a_frame_finds_its_polygons) {
  const entry *found = FoundModel();

  ASSERT_TRUE(found != 0);
  ASSERT_TRUE(found->items[1] == reinterpret_cast<uint8_t*>(polygons));
}

UTEST(made_model, it_has_a_models_two_items) {
  const entry *found = FoundModel();

  ASSERT_TRUE(found != 0);
  ASSERT_EQ(2, found->item_count);
}
