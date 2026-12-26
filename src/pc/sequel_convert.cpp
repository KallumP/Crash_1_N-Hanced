/*
 * a crash 2 or 3 model in crash 1's formats. see sequel_convert.h
 */
#include "sequel_convert.h"
#include <stdlib.h>
#include <string.h>
#include <SDL2/SDL.h>
#include "gfx/uvmap.h"
#include "sequel_level.h"
#include "standin_model.h"
#include "borrow.h"
#include "formats/tgeo.h"
#include "formats/cvtx.h"

#define REGION_SIZES   5  /* 4 to 64 texels, on each side */
#define REGION_ORDERS  24 /* the orders a region's corners can be in */
#define SEGMENTS       4
#define WORDS_ACROSS   32 /* in a segment */
#define ROWS_DOWN      32 /* places a region can start in a page, a place each 4 rows */
#define PALETTE_ROWS   128
#define COLOUR_MODE_MOST 2 /* 4-, 8- or 16-bit; 3 names none */
#define SOLID          3  /* as crash 1 blends a polygon: not at all */

static const int point_at[3] = { 0, 4, 8 };

/* the size of a region side as crash 1 numbers it, from 4 texels to 64; -1 if it has none */
static int SideSize(int texels) {
  int size;

  for (size=0;size<REGION_SIZES;size++)
    if (texels == 4 << size) { return size; }
  return -1;
}

typedef struct {
  int u[3], v[3];
  int left, top;
} corners;

static int RegionSize(corners *c) {
  int right, bottom, across, down, k;

  c->left = right = c->u[0];
  c->top = bottom = c->v[0];
  for (k=1;k<3;k++) {
    c->left = SDL_min(c->left, c->u[k]); right = SDL_max(right, c->u[k]);
    c->top = SDL_min(c->top, c->v[k]); bottom = SDL_max(bottom, c->v[k]);
  }
  across = SideSize(right - c->left + 1);
  down = SideSize(bottom - c->top + 1);
  return across < 0 || down < 0 ? -1 : across + down * REGION_SIZES;
}

/* the region of crash 1's table its corners are, in their order */
static int Region(const uint8_t *texture, const sequel_triangle *tri, texinfo *info) {
  corners c;
  int size, order, at, words, k;

  for (k=0;k<3;k++) {
    c.u[k] = texture[point_at[tri->uv_points[k]]];
    c.v[k] = texture[point_at[tri->uv_points[k]] + 1];
  }
  size = RegionSize(&c);
  words = 2 << (2 - info->color_mode);
  if (size < 0 || c.left % words || c.left / words >= WORDS_ACROSS || c.top % 4 || c.top / 4 >= ROWS_DOWN) {
    return 0;
  }
  info->offs_x = c.left / words;
  info->offs_y = c.top / 4;
  for (order=0;order<REGION_ORDERS;order++) {
    at = order * REGION_SIZES * REGION_SIZES + size;
    for (k=0;k<3 && uv_map[at][k].x == c.u[k] - c.left && uv_map[at][k].y == c.v[k] - c.top;k++);
    if (k == 3) { info->uv_idx = at; return 1; }
  }
  return 0;
}

static int TexturePage(const uint8_t *t) { return (t[7] >> 2) & 0x3F; }
static int PaletteRow(const uint8_t *t) { return (t[3] << 2) | (t[2] >> 6); }
static int PaletteColumn(const uint8_t *t) { return t[2] & 0xF; }
static int Segment(const uint8_t *t) { return t[6] & 0xF; }
static int Blending(const uint8_t *t) { return (t[6] >> 5) & 3; }
static int ColourMode(const uint8_t *t) { return (t[6] >> 7) | ((t[7] << 1) & 2); }

/* a triangle's colour, and its texture's place and how it's drawn: 0 if crash 1 can't draw its texture */
int SequelTexinfo(const sequel_model *model, const sequel_triangle *tri, texinfo *info) {
  const uint8_t *texture;
  int page;

  memset(info, 0, sizeof(*info));
  info->t1 = info->t2 = info->t3 = SEQUEL_TINT;
  info->no_cull = tri->two_sided;
  info->semi_trans = SOLID;
  if (tri->texture == SEQUEL_NO_TEXTURE) { return 1; }
  texture = model->textures + tri->texture * SEQUEL_TEXTURE_SIZE;
  page = TexturePage(texture);
  if (page >= model->page_count || PaletteRow(texture) >= PALETTE_ROWS || Segment(texture) >= SEGMENTS) { return 0; }
  info->type = 1;
  info->tpage = model->pages[page];
  info->semi_trans = Blending(texture);
  info->segment = Segment(texture);
  info->color_mode = ColourMode(texture);
  info->clut_x = PaletteColumn(texture);
  info->clut_y = PaletteRow(texture);
  return info->color_mode <= COLOUR_MODE_MOST && Region(texture, tri, info);
}

/* a page renamed for its game: its name's last letter the game's number */
eid_t SequelPageName(eid_t page, int game) {
  return (page & ~(0x3Fu << 1)) | ((uint32_t)game << 1);
}

#define TRIANGLES_MAX       4096
#define CORNERS_MAX         (UINT16_MAX / sizeof(cvtx_vertex) + 1) /* a polygon names its corners by 16-bit offsets */
#define PAGE_HEADER         20  /* a converted page's, before its one entry */
#define CRASH_3_SCALE       8   /* crash 3's vertices are 8 of its model's units each */

/* a converted vertex: a vertex of its model's, in one of its colours */
typedef struct {
  int vertex, colour;
} corner;

typedef struct {
  sequel_model sequel;
  int game;
  corner corners[CORNERS_MAX];
  int corner_count;
  tgeo_polygon polys[TRIANGLES_MAX];
  int poly_count;
  texinfo infos[TRIANGLES_MAX];
  int info_count;
} converted_model;

typedef struct {
  uint8_t *data;
  size_t size;
} pages_out;

static int CornerOf(converted_model *converted, int vertex, int colour) {
  int i;

  for (i=0;i<converted->corner_count;i++) {
    if (converted->corners[i].vertex == vertex && converted->corners[i].colour == colour) { return i; }
  }
  if (converted->corner_count == CORNERS_MAX) { return -1; }
  converted->corners[i].vertex = vertex;
  converted->corners[i].colour = colour;
  return converted->corner_count++;
}

static int InfoOf(converted_model *converted, const texinfo *info) {
  int i;

  for (i=0;i<converted->info_count;i++) {
    if (!memcmp(&converted->infos[i], info, sizeof(*info))) { return i; }
  }
  converted->infos[i] = *info;
  return converted->info_count++;
}

/* crash 1's polygons wind the other way round, as its up and depth are crash 2 and 3's swapped: a triangle's texture
   corners rewound, as AddTriangle writes its corners */
static sequel_triangle RewoundTexture(const sequel_triangle *tri) {
  sequel_triangle rewound;

  rewound = *tri;
  rewound.uv_points[1] = tri->uv_points[2];
  rewound.uv_points[2] = tri->uv_points[1];
  return rewound;
}

/* 0 if the model's broken; a triangle crash 1 can't draw the texture of is left out */
static int AddTriangle(converted_model *converted, const sequel_triangle *tri) {
  sequel_triangle rewound;
  tgeo_polygon *poly;
  texinfo info;
  int corners[3], k;

  rewound = RewoundTexture(tri);
  if (!SequelTexinfo(&converted->sequel, &rewound, &info)) { return 1; }
  if (info.type) { info.tpage = SequelPageName(info.tpage, converted->game); }
  for (k=0;k<3;k++) {
    if (tri->colours[k] >= converted->sequel.colour_count) { return 0; }
    if ((corners[k] = CornerOf(converted, tri->vertices[k], tri->colours[k])) < 0) { return 0; }
  }
  poly = &converted->polys[converted->poly_count++];
  memset(poly, 0, sizeof(*poly));
  poly->a_idx = corners[0] * sizeof(cvtx_vertex);
  poly->b_idx = corners[2] * sizeof(cvtx_vertex);
  poly->c_idx = corners[1] * sizeof(cvtx_vertex);
  poly->texinfo_idx = InfoOf(converted, &info) * (sizeof(texinfo) / sizeof(uint32_t));
  return 1;
}

static int ConvertTriangles(converted_model *converted) {
  sequel_triangle *tris;
  int i, count, ok;

  if (!(tris = (sequel_triangle*)malloc((TRIANGLES_MAX + 1) * sizeof(*tris)))) { return 0; }
  count = SequelTriangles(&converted->sequel, tris, TRIANGLES_MAX + 1);
  ok = count > 0 && count <= TRIANGLES_MAX;
  for (i=0;i<count && ok;i++)
    ok = AddTriangle(converted, &tris[i]);
  free(tris);
  return ok;
}

static converted_model *ConvertModel(uint8_t *pages, size_t size, int game, eid_t name) {
  converted_model *converted;
  entry *en;

  en = BorrowFindEntry(pages, size, name);
  if (!en || en->type != SEQUEL_MODEL_TYPE) { return 0; }
  if (!(converted = (converted_model*)calloc(1, sizeof(*converted)))) { return 0; }
  converted->game = game;
  if (!SequelReadModel(en, (size_t)(pages + size - (uint8_t*)en), &converted->sequel) || !ConvertTriangles(converted)) {
    free(converted);
    return 0;
  }
  return converted;
}

static uint8_t *Grow(pages_out *out, size_t more) {
  uint8_t *grown;

  if (!(grown = (uint8_t*)realloc(out->data, out->size + more))) { return 0; }
  memset(grown + out->size, 0, more);
  out->data = grown;
  out->size += more;
  return grown + out->size - more;
}

/* a page of one entry: its first item first_size long, each other rest_size; 0 if they don't fit it */
static entry *NewEntry(pages_out *out, eid_t eid, int type, int count, size_t first_size, size_t rest_size) {
  size_t head;
  uint8_t *at;
  page *pg;
  entry *en;
  int i;

  head = sizeof(entry) + (count + 1) * sizeof(uint32_t);
  if (PAGE_HEADER + head + first_size + (count - 1) * rest_size > PAGE_SIZE) { return 0; }
  if (!(at = Grow(out, PAGE_SIZE))) { return 0; }
  pg = (page*)at;
  pg->magic = MAGIC_PAGE;
  pg->pgid = 1;
  pg->entry_count = 1;
  pg->entry_offsets[0] = PAGE_HEADER;
  en = (entry*)(at + PAGE_HEADER);
  en->magic = MAGIC_ENTRY;
  en->eid = eid;
  en->type = type;
  en->item_count = count;
  en->item_offsets[0] = head;
  for (i=0;i<count;i++)
    en->item_offsets[i + 1] = en->item_offsets[i] + (i ? rest_size : first_size);
  return en;
}

static int PutModel(pages_out *out, const converted_model *converted, eid_t name) {
  tgeo_header *header;
  size_t header_size;
  entry *en;
  int32_t times;

  header_size = sizeof(tgeo_header) + converted->info_count * sizeof(texinfo);
  en = NewEntry(out, name, TGEO_ENTRY_TYPE, 2, header_size, converted->poly_count * sizeof(tgeo_polygon));
  if (!en) { return 0; }
  header = (tgeo_header*)((uint8_t*)en + en->item_offsets[0]);
  times = converted->game == STANDIN_CRASH_3 ? CRASH_3_SCALE : 1;
  header->poly_count = converted->poly_count;
  header->scale_x = converted->sequel.scale[0] * times;
  header->scale_y = converted->sequel.scale[1] * times;
  header->scale_z = converted->sequel.scale[2] * times;
  header->texinfo_count = converted->info_count;
  memcpy(header->texinfos, converted->infos, converted->info_count * sizeof(texinfo));
  memcpy((uint8_t*)en + en->item_offsets[1], converted->polys, converted->poly_count * sizeof(tgeo_polygon));
  return 1;
}

static void PutPages(pages_out *out, uint8_t *pages, size_t size, const converted_model *converted) {
  tpage *found, *copy;
  int i;

  for (i=0;i<converted->sequel.page_count;i++) {
    found = BorrowFindTexturePage(pages, size, converted->sequel.pages[i]);
    if (!found || !(copy = (tpage*)Grow(out, PAGE_SIZE))) { continue; }
    memcpy(copy, found, PAGE_SIZE);
    copy->eid = SequelPageName(found->eid, converted->game);
  }
}

/* the chosen animation's model and its texture pages in crash 1's formats, malloced; 0 if it can't be converted */
uint8_t *SequelConvertLevel(uint8_t *pages, size_t size, int game, eid_t anim, size_t *converted_size) {
  sequel_frame_group group;
  converted_model *converted;
  pages_out out = { 0, 0 };
  int ok;

  if (!SequelFrameGroup(pages, size, game, anim, &group)) { return 0; }
  if (!(converted = ConvertModel(pages, size, game, group.model))) { return 0; }
  PutPages(&out, pages, size, converted);
  ok = PutModel(&out, converted, group.model);
  free(converted);
  if (!ok) {
    free(out.data);
    return 0;
  }
  *converted_size = out.size;
  return out.data;
}
