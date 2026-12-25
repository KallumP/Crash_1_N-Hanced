/*
 * a crash 2 or 3 model. see sequel_model.h
 */
#include <stdlib.h>
#include <string.h>
#include "sequel_model.h"
#include "borrow.h"
#include "standin_model.h"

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

#define POLY_END  0xFFFFFFFFu
#define KEY_NONE  0x57 /* a vertex no later item names again */
#define KEYS      256

/* a strip's triangle types */
#define STRIP_ON     0 /* its vertex and the two before it */
#define STRIP_FAN    1 /* its vertex, the one before it, and its strip's start */
#define STRIP_SINGLE 2 /* three of these in a row are a triangle of their own */

/* a triangle's subtypes: the others are two-sided */
#define SUBTYPE_ONE_SIDED  1
#define SUBTYPE_TURNED     3 /* one-sided, wound the other way from its type's own */

#define ANIMATED_OFFSET(a) ((a) & 0x7FF)
#define ANIMATED_NEAREST(a) (((uint32_t)(a) >> 29) & 3) /* by distance: its nearest texture */
#define ANIMATED_DELAY(a) (((a) >> 19) & 0x7F)          /* over time: its first frame's texture */
#define ANIMATED_MASK(a) (((a) >> 12) & 0x7F)

static const uint8_t *Item(const entry *en, int idx, size_t *size) {
  *size = en->item_offsets[idx + 1] - en->item_offsets[idx];
  return (const uint8_t*)en + en->item_offsets[idx];
}

/* an item of count elements of each size; 0 if its size isn't that */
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

static int IsColourItem(uint32_t item) { return (item & 0xFFFF0000u) == 0; }
static int ItemColour(uint32_t item) { return (item >> 9) & 0x7F; } /* a colour item's second colour too */
static int FirstColour(uint32_t item) { return (item >> 2) & 0x7F; }
static int StripType(uint32_t item) { return (item >> 30) & 3; }
static int Subtype(uint32_t item) { return (item >> 28) & 3; }
static int NamesKeyAgain(uint32_t item) { return (item >> 26) & 1; }
static int Key(uint32_t item) { return (item >> 16) & 0xFF; }
static int TextureOf(uint32_t item) { return item & 0xFF; }
static int IsAnimated(uint32_t item) { return (item >> 8) & 1; }

/* where its triangles end: the end item, or its last */
static int ItemCount(const sequel_model *model) {
  int i;

  for (i=0;i<model->poly_count && model->polys[i] != POLY_END;i++);
  return i;
}

/* each triangle item's vertex, by its order among them: a new one, or the one its key last named; how many, or -1 if
   one names again a key never named */
static int NumberVertices(const uint32_t *items, int count, int *vertices) {
  int keys[KEYS];
  int i, made, at;

  memset(keys, -1, sizeof(keys));
  for (i=0, made=0, at=0;i<count;i++) {
    if (IsColourItem(items[i])) { continue; }
    if (NamesKeyAgain(items[i])) {
      if (keys[Key(items[i])] < 0) { return -1; }
      vertices[at++] = keys[Key(items[i])];
      continue;
    }
    if (Key(items[i]) != KEY_NONE) { keys[Key(items[i])] = made; }
    vertices[at++] = made++;
  }
  return at;
}

/* the texture a triangle item shows, at its first frame or nearest; 0 if it names one the model hasn't */
static int TextureShown(const sequel_model *model, uint32_t item, int *texture) {
  int32_t animated;
  int idx;

  *texture = SEQUEL_NO_TEXTURE;
  idx = TextureOf(item) - 1;
  if (!IsAnimated(item)) {
    if (idx >= model->texture_count) { return 0; }
    if (idx >= 0) { *texture = idx; }
    return 1;
  }
  if (++idx >= model->animated_count) { return 0; }
  animated = model->animated[idx];
  if (!ANIMATED_OFFSET(animated)) { return 1; }
  idx = ANIMATED_OFFSET(animated) - 1;
  idx += animated < 0 ? ANIMATED_NEAREST(animated) : ANIMATED_DELAY(animated) & ANIMATED_MASK(animated);
  if (idx >= model->texture_count) { return 0; }
  *texture = idx;
  return 1;
}

/* where the strips are as they're read */
typedef struct {
  const sequel_model *model;
  const uint32_t *items;
  int count;           /* items before the end */
  const int *vertices; /* each triangle item's */
  int vertex_count;
  int last_colour_item, last_not_fan_item, last_triangle_item; /* items, by their place among all */
  int last_single_vertex, last_on_vertex;                    /* triangle items, by their vertex's place */
} strips;

/* what an item makes */
typedef enum { BROKEN_MODEL = 0, TRIANGLE_MADE = 1, NO_TRIANGLE = -1 } made_result;

static int ColourAt(const strips *s, int idx, int *colour) {
  if (idx < 0 || IsColourItem(s->items[idx])) { return 0; }
  *colour = ItemColour(s->items[idx]);
  return 1;
}

static int ColourItemColour(const strips *s, int second, int *colour) {
  if (s->last_colour_item < 0) { return 0; }
  *colour = second ? ItemColour(s->items[s->last_colour_item]) : FirstColour(s->items[s->last_colour_item]);
  return 1;
}

/* the colour of the corner back from item idx: a colour item just before it gives it, else the item there */
static int ColourBack(const strips *s, int idx, int back, int *colour) {
  if (s->last_colour_item + 1 == idx) { return ColourItemColour(s, back == 2, colour); }
  if (back == 2 && s->last_colour_item + 2 == idx) { return ColourItemColour(s, 0, colour); }
  return ColourAt(s, idx - back, colour);
}

static int VertexAt(const strips *s, int at, int *vertex) {
  if (at < 0 || at >= s->vertex_count) { return 0; }
  *vertex = s->vertices[at];
  return 1;
}

static int OnStrip(strips *s, int idx, int at, int *v, int *c) {
  s->last_on_vertex = at;
  s->last_not_fan_item = idx;
  return VertexAt(s, at, &v[0]) && VertexAt(s, at - 1, &v[1]) && VertexAt(s, at - 2, &v[2])
    && ColourBack(s, idx, 1, &c[1]) && ColourBack(s, idx, 2, &c[2]);
}

/* a fan's third corner's colour, by where the last colour item is against the strip's last item not a fan's */
static int FanColour(const strips *s, int *colour) {
  int base;

  base = s->last_not_fan_item - 2;
  if (s->last_colour_item < base) { return ColourAt(s, base, colour); }
  return ColourItemColour(s, s->last_colour_item != base, colour);
}

static int OnFan(strips *s, int idx, int at, int *v, int *c) {
  int start;

  start = s->last_single_vertex > s->last_on_vertex ? s->last_single_vertex : s->last_on_vertex - 2;
  return VertexAt(s, at, &v[0]) && VertexAt(s, at - 1, &v[1]) && VertexAt(s, start, &v[2])
    && ColourBack(s, idx, 1, &c[1]) && FanColour(s, &c[2]);
}

/* the first of three singles in a row is a triangle; none for the others, or one too near the end */
static made_result Single(strips *s, int idx, int at, int *v, int *c) {
  int made;

  made = idx + 2 < s->model->poly_count && s->last_triangle_item + 2 < idx;
  if (made) {
    s->last_triangle_item = idx;
    made = VertexAt(s, at, &v[0]) && VertexAt(s, at + 1, &v[1]) && VertexAt(s, at + 2, &v[2])
      && ColourAt(s, idx + 1, &c[1]) && ColourAt(s, idx + 2, &c[2]);
    if (!made) { return BROKEN_MODEL; }
  }
  s->last_single_vertex = at;
  s->last_not_fan_item = idx;
  return made ? TRIANGLE_MADE : NO_TRIANGLE;
}

/* a triangle's corners as drawn: some are drawn back to front, their texture with them or not */
static void Corners(uint32_t item, const int *v, const int *c, sequel_triangle *tri) {
  int type, subtype, flip, uv_back, k;

  type = StripType(item);
  subtype = Subtype(item);
  tri->two_sided = subtype != SUBTYPE_ONE_SIDED && subtype != SUBTYPE_TURNED;
  flip = ((type == STRIP_SINGLE) ^ (subtype == SUBTYPE_TURNED)) && !tri->two_sided;
  uv_back = (type != STRIP_SINGLE && !flip) || (type == STRIP_SINGLE && subtype == SUBTYPE_ONE_SIDED);
  for (k=0;k<3;k++) {
    tri->vertices[k] = v[flip ? 2 - k : k];
    tri->colours[k] = c[flip ? 2 - k : k];
    tri->uv_points[k] = uv_back ? 2 - k : k;
  }
}

/* the triangle item idx makes, if any */
static made_result TriangleOf(strips *s, int idx, int at, sequel_triangle *tri) {
  int v[3], c[3];
  made_result made;

  c[0] = ItemColour(s->items[idx]);
  switch (StripType(s->items[idx])) {
  case STRIP_ON: made = OnStrip(s, idx, at, v, c) ? TRIANGLE_MADE : BROKEN_MODEL; break;
  case STRIP_FAN: made = OnFan(s, idx, at, v, c) ? TRIANGLE_MADE : BROKEN_MODEL; break;
  case STRIP_SINGLE: made = Single(s, idx, at, v, c); break;
  default: return NO_TRIANGLE;
  }
  if (made != TRIANGLE_MADE) { return made; }
  Corners(s->items[idx], v, c, tri);
  return TextureShown(s->model, s->items[idx], &tri->texture) ? TRIANGLE_MADE : NO_TRIANGLE;
}

static int ReadStrips(strips *s, sequel_triangle *tris, int most) {
  int i, at, count;
  made_result made;

  for (i=0, at=0, count=0;i<s->count && count<most;i++) {
    if (IsColourItem(s->items[i])) {
      s->last_colour_item = i;
      continue;
    }
    made = TriangleOf(s, i, at++, &tris[count]);
    if (made == BROKEN_MODEL) { return -1; }
    if (made == TRIANGLE_MADE) { count++; }
  }
  return count;
}

/* its triangles, up to most; -1 if its strips are broken */
int SequelTriangles(const sequel_model *model, sequel_triangle *tris, int most) {
  strips s;
  int *vertices;
  int count;

  memset(&s, 0, sizeof(s));
  s.model = model;
  s.items = model->polys;
  s.count = ItemCount(model);
  s.last_colour_item = s.last_single_vertex = s.last_on_vertex = s.last_not_fan_item = -1;
  s.last_triangle_item = -3;
  vertices = (int*)malloc(sizeof(int) * (s.count ? s.count : 1));
  if (!vertices) { return -1; }
  s.vertices = vertices;
  s.vertex_count = NumberVertices(s.items, s.count, vertices);
  count = s.vertex_count < 0 ? -1 : ReadStrips(&s, tris, most);
  free(vertices);
  return count;
}

/* where a frame's fields are: crash 3's has 4 more bytes before its counts */
typedef struct {
  int vertex_count, collision_count, header_size, header_end;
} frame_layout;

#define FRAME_MODEL        16 /* crash 2's */
#define COLLISION_SIZE     0x28
#define RESET_BITS         7  /* an axis of these bits starts again from 0 */

/* a compressed vertex's position word: each axis' bits of delta, and where it starts (x in steps of 2) */
#define POSITION_X_BITS(p)  (((p) >> 6) & 7)
#define POSITION_Z_BITS(p)  (((p) >> 3) & 7)
#define POSITION_Y_BITS(p)  ((p) & 7)
#define POSITION_X_START(p) ((((p) >> 25) & 0x7F) << 1)
#define POSITION_Z_START(p) (((p) >> 17) & 0xFF)
#define POSITION_Y_START(p) (((p) >> 9) & 0xFF)

static int Layout(const uint8_t *frame, size_t size, int game, frame_layout *layout) {
  int counts, header_size_at;

  counts = game == STANDIN_CRASH_3 ? 16 : 8;
  header_size_at = game == STANDIN_CRASH_3 ? 24 : 20;
  if (size < (size_t)header_size_at + 4) { return 0; }
  layout->vertex_count = SequelRead32(frame, counts);
  layout->collision_count = SequelRead32(frame, counts + 4);
  layout->header_size = SequelRead32(frame, header_size_at);
  if (layout->collision_count < 0 || layout->collision_count > (int)(size / COLLISION_SIZE)) { return 0; }
  layout->header_end = header_size_at + 4 + layout->collision_count * COLLISION_SIZE;
  return layout->header_size >= layout->header_end && (size_t)layout->header_size <= size;
}

eid_t SequelFrameModel(const uint8_t *frame, size_t size) {
  if (size < FRAME_MODEL + 4) { return 0; }
  return (eid_t)SequelRead32(frame, FRAME_MODEL);
}

/* a frame's bits after its header, each word's top bit first */
typedef struct {
  const uint8_t *data;
  size_t count, at;
} frame_bits;

static int Bit(frame_bits *bits) {
  uint32_t word;
  size_t at;

  at = bits->at++;
  memcpy(&word, bits->data + (at / 32) * 4, 4);
  return (word >> (31 - at % 32)) & 1;
}

/* a delta of count bits after its sign */
static int Delta(frame_bits *bits, int count) {
  int value, i;

  value = Bit(bits) ? -(1 << count) : 0;
  for (i=count-1;i>=0;i--)
    value |= Bit(bits) << i;
  return value;
}

static int PositionBits(uint32_t position) {
  return 3 + POSITION_X_BITS(position) + POSITION_Z_BITS(position) + POSITION_Y_BITS(position);
}

/* each vertex a delta from the one before on each axis, from its position's start */
static int Decompressed(frame_bits *bits, const sequel_model *model, sequel_vertex *vertices) {
  uint32_t p;
  int x, y, z, i;
  size_t needed;

  for (i=0, needed=bits->at;i<model->position_count;i++)
    needed += PositionBits(model->positions[i]);
  if (needed > bits->count) { return 0; }
  for (i=0, x=y=z=0;i<model->position_count;i++) {
    p = model->positions[i];
    if (POSITION_X_BITS(p) == RESET_BITS) { x = 0; }
    if (POSITION_Y_BITS(p) == RESET_BITS) { y = 0; }
    if (POSITION_Z_BITS(p) == RESET_BITS) { z = 0; }
    x = (x + Delta(bits, POSITION_X_BITS(p)) + POSITION_X_START(p)) & 0xFF;
    z = (z + Delta(bits, POSITION_Z_BITS(p)) + POSITION_Z_START(p)) & 0xFF;
    y = (y + Delta(bits, POSITION_Y_BITS(p)) + POSITION_Y_START(p)) & 0xFF;
    vertices[i].x = x;
    vertices[i].y = y;
    vertices[i].z = z;
  }
  return 1;
}

/* its model's own vertices: x, y and z each a unit of its model; how many, or -1 if it can't be read */
int SequelFrameVertices(const uint8_t *frame, size_t size, int game, const sequel_model *model,
  int16_t offset[3], sequel_vertex *vertices, int most) {
  frame_layout layout;
  frame_bits bits;
  size_t own_at;
  int special, count;

  if (!Layout(frame, size, game, &layout)) { return -1; }
  memcpy(offset, frame, 3 * sizeof(int16_t));
  special = (layout.header_size - layout.header_end) / 3;
  count = model->positions ? model->position_count : layout.vertex_count - special;
  if (count < 0 || count > most) { return -1; }
  if (model->positions) {
    bits.data = frame + layout.header_end;
    bits.count = (size - layout.header_end) / 4 * 32;
    bits.at = (size_t)special * 24;
    return Decompressed(&bits, model, vertices) ? count : -1;
  }
  own_at = layout.header_end + (size_t)special * 3;
  if (own_at + (size_t)count * 3 > size) { return -1; }
  memcpy(vertices, frame + own_at, (size_t)count * 3);
  return count;
}
