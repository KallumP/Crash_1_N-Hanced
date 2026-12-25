/*
 * a crash 2 or 3 model. see sequel_model.h
 */
#include <stdlib.h>
#include <string.h>
#include "sequel_model.h"
#include "borrow.h"

#define INFO_SIZE           0x50
#define INFO_SCALE          0x00
#define INFO_PAGES          0x0C
#define INFO_POLY_COUNT     0x2C
#define INFO_TEXTURE_COUNT  0x34
#define INFO_VERTEX_COUNT   0x38
#define INFO_COLOUR_COUNT   0x3C
#define INFO_PAGE_COUNT     0x40
#define INFO_ANIMATED_COUNT 0x48
#define INFO_SPECIAL_COUNT  0x4C

#define PLAIN_ITEMS      5
#define COMPRESSED_ITEMS 6 /* and how its frames are compressed */

static const uint8_t *Item(const entry *en, int idx, size_t *size) {
  *size = en->item_offsets[idx + 1] - en->item_offsets[idx];
  return (const uint8_t*)en + en->item_offsets[idx];
}

static const uint8_t *Counted(const entry *en, int idx, int32_t count, size_t each) {
  const uint8_t *item;
  size_t size;

  item = Item(en, idx, &size);
  if (count < 0 || size % each || size / each != (size_t)count) { return 0; }
  return item;
}

static int ReadPages(const uint8_t *info, sequel_model *model) {
  int i;

  model->page_count = SequelRead32(info, INFO_PAGE_COUNT);
  if (model->page_count < 0 || model->page_count > SEQUEL_MODEL_PAGES_MAX) { return 0; }
  for (i=0;i<model->page_count;i++)
    model->pages[i] = (eid_t)SequelRead32(info, INFO_PAGES + 4*i);
  return 1;
}

static int ReadCompression(const entry *en, const uint8_t *info, sequel_model *model) {
  model->special_count = SequelRead32(info, INFO_SPECIAL_COUNT);
  model->position_count = SequelRead32(info, INFO_VERTEX_COUNT) - model->special_count;
  model->positions = (const uint32_t*)Counted(en, 5, model->position_count, 4);
  model->vertex_count = model->position_count;
  return model->positions != 0;
}

int SequelReadModel(const entry *en, size_t room, sequel_model *model) {
  const uint8_t *info;
  size_t size;
  int i;

  memset(model, 0, sizeof(*model));
  if (en->item_count != PLAIN_ITEMS && en->item_count != COMPRESSED_ITEMS) { return 0; }
  if (!BorrowItemsFit(en, room)) { return 0; }
  info = Item(en, 0, &size);
  if (size < INFO_SIZE || !ReadPages(info, model)) { return 0; }
  for (i=0;i<3;i++)
    model->scale[i] = SequelRead32(info, INFO_SCALE + 4*i);
  model->poly_count = SequelRead32(info, INFO_POLY_COUNT);
  model->colour_count = SequelRead32(info, INFO_COLOUR_COUNT);
  model->texture_count = SequelRead32(info, INFO_TEXTURE_COUNT);
  model->animated_count = SequelRead32(info, INFO_ANIMATED_COUNT);
  model->vertex_count = SequelRead32(info, INFO_VERTEX_COUNT);
  model->polys = (const uint32_t*)Counted(en, 1, model->poly_count, 4);
  model->colours = Counted(en, 2, model->colour_count, 4);
  model->textures = Counted(en, 3, model->texture_count, SEQUEL_TEXTURE_SIZE);
  model->animated = (const int32_t*)Counted(en, 4, model->animated_count, 4);
  if (!model->polys || !model->colours || !model->textures || !model->animated) { return 0; }
  return en->item_count == PLAIN_ITEMS || ReadCompression(en, info, model);
}

int SequelTriangles(const sequel_model *model, sequel_triangle *tris, int most) {
  (void)model; (void)tris; (void)most;
  return -1;
}
