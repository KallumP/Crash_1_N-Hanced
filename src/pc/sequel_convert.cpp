/*
 * a crash 2 or 3 model in crash 1's formats. see sequel_convert.h
 */
#include "sequel_convert.h"
#include <stdlib.h>
#include <string.h>
#include <SDL2/SDL.h>
#include "gfx/uvmap.h"
#include "entry_name.h"
#include "sequel_level.h"
#include "sequel_parts.h"
#include "sequel_resample.h"
#include "standin_model.h"
#include "standin.h"
#include "borrow.h"
#include "formats/tgeo.h"
#include "formats/cvtx.h"

#define REGION_SIZES   5  /* 4 to 64 texels, on each side */
#define REGION_ORDERS  24 /* the orders a region's corners can be in */
#define WORDS_ACROSS   32 /* in a segment */
#define ROWS_DOWN      32 /* places a region can start in a page, a place each 4 rows */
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
  page = SequelTexturePage(texture);
  if (page >= model->page_count || SequelPaletteRow(texture) >= SEQUEL_PALETTE_ROWS
    || SequelSegment(texture) >= SEQUEL_SEGMENTS) { return 0; }
  info->type = 1;
  info->tpage = model->pages[page];
  info->semi_trans = SequelBlending(texture);
  info->segment = SequelSegment(texture);
  info->color_mode = SequelColourMode(texture);
  info->clut_x = SequelPaletteColumn(texture);
  info->clut_y = SequelPaletteRow(texture);
  return info->color_mode <= SEQUEL_COLOUR_MODE_MOST && Region(texture, tri, info);
}

#define PAGE_LETTERS 10 /* a page's last letter is one of these on, so no page is named as a model is */

static eid_t LastLetter(eid_t name, int letter) {
  return (name & ~(0x3Fu << 1)) | ((uint32_t)letter << 1);
}

/* renamed for its game: its name's last letter the game's number. all three games have a Cr10G */
eid_t SequelModelName(eid_t model, int game) {
  return LastLetter(model, game);
}

eid_t SequelPageName(eid_t page, int game) {
  return LastLetter(page, PAGE_LETTERS + game);
}

#define TRIANGLES_MAX       4096
#define CORNERS_MAX         (UINT16_MAX / sizeof(cvtx_vertex) + 1) /* a polygon names its corners by 16-bit offsets */
#define PAGE_HEADER         20  /* a converted page's, before its one entry */
#define PLACE_MIDDLE        128
#define CRASH_3_SCALE       8   /* crash 3's vertices are 8 of its model's units each */

/* a converted vertex: a vertex of its model's, in one of its colours */
typedef struct {
  int vertex, colour;
} corner;

typedef struct {
  sequel_model sequel;
  int game;
  uint8_t *pages; /* its level's */
  size_t size;
  const sequel_change *change; /* how it's drawn other than as it's stored; 0 if it isn't */
  sequel_own_pages own; /* the textures crash 1 has no region for, or all of them */
  int all_own;
  corner corners[CORNERS_MAX];
  int corner_count;
  int vertices_needed; /* each frame must have this many */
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
  converted->vertices_needed = SDL_max(converted->vertices_needed, vertex + 1);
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

/* where its texture is, on its page renamed for its game, or redrawn on one of the model's own; 0 if it can't be read */
static int TriangleTexture(converted_model *converted, const sequel_triangle *tri, texinfo *info) {
  const tpage *from;
  int page;

  if (SequelTexinfo(&converted->sequel, tri, info) && !(converted->all_own && info->type)) {
    if (info->type) { info->tpage = SequelPageName(info->tpage, converted->game); }
    return 1;
  }
  page = SequelTexturePage(converted->sequel.textures + tri->texture * SEQUEL_TEXTURE_SIZE);
  if (page >= converted->sequel.page_count) { return 0; }
  from = BorrowFindTexturePage(converted->pages, converted->size, converted->sequel.pages[page]);
  return from && SequelResample(&converted->own, from, &converted->sequel, tri, info);
}

/* 0 if the model's broken; a triangle crash 1 can't draw the texture of is left out */
static int AddTriangle(converted_model *converted, const sequel_triangle *tri) {
  sequel_triangle rewound;
  tgeo_polygon *poly;
  texinfo info;
  int corners[3], k;

  rewound = RewoundTexture(tri);
  if (!TriangleTexture(converted, &rewound, &info)) { return 1; }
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
  if (ok && converted->change && converted->change->part != SEQUEL_WHOLE)
    count = SequelKeepPart(tris, count, converted->change->part);
  for (i=0;i<count && ok;i++)
    ok = AddTriangle(converted, &tris[i]);
  free(tris);
  return ok;
}

static void FreeModel(converted_model *converted) {
  SequelFreeOwnPages(&converted->own);
  free(converted);
}

static converted_model *ConvertModelAs(uint8_t *pages, size_t size, int game, eid_t name, int all_own) {
  converted_model *converted;
  entry *en;

  en = BorrowFindEntry(pages, size, name);
  if (!en || en->type != SEQUEL_MODEL_TYPE) { return 0; }
  if (!(converted = (converted_model*)calloc(1, sizeof(*converted)))) { return 0; }
  converted->game = converted->own.game = game;
  converted->own.model = name;
  converted->all_own = all_own;
  converted->change = SequelChange(name);
  converted->pages = pages;
  converted->size = size;
  if (!SequelReadModel(en, (size_t)(pages + size - (uint8_t*)en), &converted->sequel) || !ConvertTriangles(converted)) {
    FreeModel(converted);
    return 0;
  }
  return converted;
}

static int IsPageDrawn(const converted_model *converted, eid_t page) {
  int i;

  for (i=0;i<converted->info_count;i++) {
    if (converted->infos[i].type && converted->infos[i].tpage == SequelPageName(page, converted->game)) { return 1; }
  }
  return 0;
}

static int DrawnPageCount(const converted_model *converted) {
  int i, count;

  count = converted->own.count;
  for (i=0;i<converted->sequel.page_count;i++)
    count += IsPageDrawn(converted, converted->sequel.pages[i]);
  return count;
}

/* a level has few free texture slots: a model with a page of its own has every texture on it, if that's fewer pages */
static converted_model *ConvertModel(uint8_t *pages, size_t size, int game, eid_t name) {
  converted_model *mixed, *all_own;

  mixed = ConvertModelAs(pages, size, game, name, 0);
  if (!mixed || !mixed->own.count || !(all_own = ConvertModelAs(pages, size, game, name, 1))) { return mixed; }
  if (all_own->poly_count < mixed->poly_count || DrawnPageCount(all_own) >= DrawnPageCount(mixed)) {
    FreeModel(all_own);
    return mixed;
  }
  FreeModel(mixed);
  return all_own;
}

static uint8_t *Grow(pages_out *out, size_t more) {
  uint8_t *grown;

  if (!(grown = (uint8_t*)realloc(out->data, out->size + more))) { return 0; }
  memset(grown + out->size, 0, more);
  out->data = grown;
  out->size += more;
  return grown + out->size - more;
}

/* a page, or as many as it needs, of one entry: its first item first_size long, each other rest_size */
static entry *NewEntry(pages_out *out, eid_t eid, int type, int count, size_t first_size, size_t rest_size) {
  size_t head, pages;
  uint8_t *at;
  page *pg;
  entry *en;
  int i;

  head = sizeof(entry) + (count + 1) * sizeof(uint32_t);
  pages = (PAGE_HEADER + head + first_size + (count - 1) * rest_size + PAGE_SIZE - 1) / PAGE_SIZE;
  if (!(at = Grow(out, pages * PAGE_SIZE))) { return 0; }
  pg = (page*)at;
  pg->magic = MAGIC_PAGE;
  pg->type = pages > 1 || count >= ENTRY_ITEMS_MAX ? BORROW_LONG_PAGE_TYPE : 0;
  pg->pgid = pages;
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
  header->texinfo_count = converted->info_count * (sizeof(texinfo) / sizeof(uint32_t)); /* the words they take */
  memcpy(header->texinfos, converted->infos, converted->info_count * sizeof(texinfo));
  memcpy((uint8_t*)en + en->item_offsets[1], converted->polys, converted->poly_count * sizeof(tgeo_polygon));
  return 1;
}

/* the pages its triangles are drawn from: its own, then its level's, renamed */
static void PutPages(pages_out *out, uint8_t *pages, size_t size, const converted_model *converted) {
  tpage *found, *copy;
  int i;

  for (i=0;i<converted->own.count;i++) {
    if ((copy = (tpage*)Grow(out, PAGE_SIZE))) { memcpy(copy, converted->own.pages[i].page, PAGE_SIZE); }
  }
  for (i=0;i<converted->sequel.page_count;i++) {
    if (!IsPageDrawn(converted, converted->sequel.pages[i])) { continue; }
    found = BorrowFindTexturePage(pages, size, converted->sequel.pages[i]);
    if (!found || !(copy = (tpage*)Grow(out, PAGE_SIZE))) { continue; }
    memcpy(copy, found, PAGE_SIZE);
    copy->eid = SequelPageName(found->eid, converted->game);
  }
}

/* an animation's own frames: each one's place, and the vertices its model's triangles need */
typedef struct {
  int count;
  int16_t (*places)[3];
  sequel_vertex *vertices;
} own_frames;

/* each frame's place and the vertices its corners use; read holds any one frame's vertices */
static int ReadEachFrame(const entry *anim, const converted_model *converted, own_frames *own, sequel_vertex *read) {
  const uint8_t *frame;
  size_t frame_size, needed;
  int i, count;

  needed = converted->vertices_needed * sizeof(sequel_vertex);
  for (i=0;i<own->count;i++) {
    frame = (const uint8_t*)anim + anim->item_offsets[i];
    frame_size = anim->item_offsets[i + 1] - anim->item_offsets[i];
    count = SequelFrameVertices(frame, frame_size, converted->game, &converted->sequel, own->places[i], read,
      SEQUEL_FRAME_VERTICES_MAX);
    if (count < converted->vertices_needed) { return 0; }
    memcpy(&own->vertices[i * converted->vertices_needed], read, needed);
  }
  return 1;
}

static int ReadFrames(const entry *anim, size_t room, const converted_model *converted, own_frames *own) {
  sequel_vertex *read;
  size_t vertices_size;
  int ok;

  own->places = 0;
  own->vertices = 0;
  if (!BorrowItemsFit(anim, room) || anim->item_count < 1) { return 0; }
  own->count = anim->item_count;
  vertices_size = (size_t)own->count * converted->vertices_needed * sizeof(sequel_vertex);
  own->places = (int16_t(*)[3])malloc(own->count * sizeof(*own->places));
  own->vertices = (sequel_vertex*)malloc(vertices_size ? vertices_size : 1);
  read = (sequel_vertex*)malloc(SEQUEL_FRAME_VERTICES_MAX * sizeof(*read));
  ok = own->places && own->vertices && read && ReadEachFrame(anim, converted, own, read);
  free(read);
  return ok;
}

/* the two places' middle, in crash 1's units: a quarter of crash 2's, or a 32nd of crash 3's, its scale 8 times */
static int32_t Place(int16_t first, int16_t second, int game) {
  return PLACE_MIDDLE + ((first + second) >> (game == STANDIN_CRASH_3 ? 6 : 3));
}

static int IsLit(const sequel_change *change) {
  return change && (change->light[0] || change->light[1] || change->light[2]);
}

static void PutColour(cvtx_vertex *v, const converted_model *converted, const uint8_t *own) {
  uint8_t colour[3];

  memcpy(colour, own, sizeof(colour));
  if (IsLit(converted->change))
    SequelLitColour(own, converted->change->light, colour);
  v->r = colour[0]; v->g = colour[1]; v->b = colour[2];
}

/* halfway between two of its own frames, which can be the same one */
static void PutFrame(cvtx_frame *frame, const converted_model *converted, eid_t model, const own_frames *own, int a,
  int b) {
  const sequel_vertex *va, *vb;
  cvtx_vertex *v;
  int i;

  frame->length = converted->corner_count;
  frame->tgeo = model;
  frame->x = Place(own->places[a][0], own->places[b][0], converted->game);
  frame->y = Place(own->places[a][1], own->places[b][1], converted->game);
  frame->z = Place(own->places[a][2], own->places[b][2], converted->game);
  for (i=0;i<converted->corner_count;i++) {
    va = &own->vertices[a * converted->vertices_needed + converted->corners[i].vertex];
    vb = &own->vertices[b * converted->vertices_needed + converted->corners[i].vertex];
    v = &frame->vertices[i];
    v->x = (va->x + vb->x) / 2;
    v->y = (va->z + vb->z) / 2; /* crash 1's up is their depth, and its depth their up */
    v->z = (va->y + vb->y) / 2;
    PutColour(v, converted, converted->sequel.colours + converted->corners[i].colour * 4);
  }
}

/* the middle of its vertices on one axis, about its model's middle */
static int32_t VerticesMiddle(const cvtx_frame *frame, uint8_t cvtx_vertex::*axis) {
  int32_t low, high;
  uint32_t i;

  low = INT32_MAX;
  high = INT32_MIN;
  for (i=0;i<frame->length;i++) {
    low = SDL_min(low, frame->vertices[i].*axis);
    high = SDL_max(high, frame->vertices[i].*axis);
  }
  return (low + high) / 2 - PLACE_MIDDLE;
}

/* each frame moved the same, centred by one of them: each animation is placed where it is in its own scene */
static void CentreFrames(entry *en, int by) {
  cvtx_frame *frame;
  int32_t across, depth;
  int f;

  frame = (cvtx_frame*)((uint8_t*)en + en->item_offsets[SDL_min(by, en->item_count - 1)]);
  if (!frame->length) { return; }
  across = frame->x + VerticesMiddle(frame, &cvtx_vertex::x);
  depth = frame->z + VerticesMiddle(frame, &cvtx_vertex::z);
  for (f=0;f<en->item_count;f++) {
    frame = (cvtx_frame*)((uint8_t*)en + en->item_offsets[f]);
    frame->x -= across;
    frame->z -= depth;
  }
}

/* each frame its group shows: an interpolated group's every other one halfway between two of its own */
static int PutFrames(pages_out *out, const converted_model *converted, eid_t model, eid_t name, const own_frames *own,
  const sequel_frame_group *group) {
  size_t frame_size;
  entry *en;
  int f, a, b;

  frame_size = (sizeof(cvtx_frame) + converted->corner_count * sizeof(cvtx_vertex) + 3) / 4 * 4;
  if (group->frame_count < 1 || group->frame_count >= BORROW_LONG_ENTRY_ITEMS_MAX) { return 0; }
  en = NewEntry(out, name, STANDIN_COLOURED_ANIM_TYPE, group->frame_count, frame_size, frame_size);
  if (!en) { return 0; }
  for (f=0;f<group->frame_count;f++) {
    a = SDL_min(group->interpolated ? f / 2 : f, own->count - 1);
    b = SDL_min(group->interpolated ? (f + 1) / 2 : f, own->count - 1);
    PutFrame((cvtx_frame*)((uint8_t*)en + en->item_offsets[f]), converted, model, own, a, b);
  }
  CentreFrames(en, SequelCentredFrame(name));
  return 1;
}

static int PutAnim(pages_out *out, const converted_model *converted, eid_t model, const entry *anim, size_t room,
  const sequel_frame_group *group) {
  own_frames own;
  int put;

  put = ReadFrames(anim, room, converted, &own) && PutFrames(out, converted, model, anim->eid, &own, group);
  free(own.places);
  free(own.vertices);
  return put;
}

#define GROUPS_MAX 4096

typedef struct {
  uint8_t *pages;
  size_t size;
  const converted_model *model;
  eid_t model_name, chosen;
  int chosen_put;
  sequel_frame_group *groups; /* the level's */
  int group_count;
} anim_search;

/* the animation's group, its model named by its first frame if crash 2's; 0 if it has none */
static int GroupOf(const anim_search *search, const entry *anim, size_t room, sequel_frame_group *group) {
  int i;

  for (i=0;i<search->group_count && search->groups[i].anim != anim->eid;i++);
  if (i == search->group_count) { return 0; }
  *group = search->groups[i];
  if (search->model->game == STANDIN_CRASH_3) { return 1; }
  if (!BorrowItemsFit(anim, room) || anim->item_count < 1) { return 0; }
  group->model = SequelFrameModel((const uint8_t*)anim + anim->item_offsets[0],
    anim->item_offsets[1] - anim->item_offsets[0]);
  return 1;
}

static void PutPageAnims(pages_out *out, const page *pg, anim_search *search) {
  sequel_frame_group group;
  const entry *en;
  size_t room;
  uint32_t i;
  int put;

  for (i=0;i<pg->entry_count && i<PAGE_ENTRIES_MAX;i++) {
    en = BorrowPageEntry(pg, i, sizeof(entry) + 2 * sizeof(uint32_t));
    if (!en || en->magic != MAGIC_ENTRY || en->type != SEQUEL_ANIM_TYPE) { continue; }
    room = BorrowPageBytes(pg) - pg->entry_offsets[i];
    if (!GroupOf(search, en, room, &group) || group.model != search->model_name) { continue; }
    put = PutAnim(out, search->model, SequelModelName(search->model_name, search->model->game), en, room, &group);
    if (put && en->eid == search->chosen) { search->chosen_put = 1; }
  }
}

/* every animation of the model: 0 if the chosen one isn't among them */
static int PutAnims(pages_out *out, anim_search *search) {
  const page *pg;
  size_t at;

  for (at=0;(pg = BorrowNextPage(search->pages, search->size, &at));) {
    if (BorrowIsEntryPage(pg))
      PutPageAnims(out, pg, search);
  }
  return search->chosen_put;
}

/* a model with its texture pages and every animation of it: 0 if it or the chosen animation can't be converted */
static int PutModelAndAnims(pages_out *out, anim_search *search, int game, eid_t model) {
  converted_model *converted;
  int put;

  if (!(converted = ConvertModel(search->pages, search->size, game, model))) { return 0; }
  search->model = converted;
  search->model_name = model;
  PutPages(out, search->pages, search->size, converted);
  put = PutModel(out, converted, SequelModelName(model, game)) && PutAnims(out, search);
  FreeModel(converted);
  return put;
}

/* crash spins as a model of its own, a whirlwind; 0 for any other */
static eid_t SpinModel(eid_t model) {
  return model == EntryNameToEid("Cr10G") ? EntryNameToEid("WiBlG") : 0;
}

/* the chosen animation's level in crash 1's formats, malloced; 0 if its model or it can't be converted */
uint8_t *SequelConvertLevel(uint8_t *pages, size_t size, int game, eid_t anim, size_t *converted_size) {
  sequel_frame_group group;
  pages_out out = { 0, 0 };
  anim_search search;
  eid_t spin;
  int ok;

  if (!SequelFrameGroup(pages, size, game, anim, &group)) { return 0; }
  search.pages = pages;
  search.size = size;
  search.chosen = anim;
  search.chosen_put = 0;
  search.groups = (sequel_frame_group*)malloc(GROUPS_MAX * sizeof(*search.groups));
  search.group_count = search.groups ? SequelFrameGroups(pages, size, game, search.groups, GROUPS_MAX) : 0;
  ok = search.groups && PutModelAndAnims(&out, &search, game, group.model);
  if (ok && (spin = SpinModel(group.model))) { PutModelAndAnims(&out, &search, game, spin); }
  free(search.groups);
  if (!ok) {
    free(out.data);
    return 0;
  }
  *converted_size = out.size;
  return out.data;
}

/* the level file's chosen animation in crash 1's formats, as SequelConvertLevel gives it */
uint8_t *SequelReadConverted(const char *nsf_path, int game, eid_t anim, size_t *converted_size) {
  uint8_t *nsf, *pages, *converted;
  size_t nsf_size, size;

  if (!(nsf = (uint8_t*)SDL_LoadFile(nsf_path, &nsf_size))) { return 0; }
  pages = SequelLevelPages(nsf, nsf_size, &size);
  SDL_free(nsf);
  if (!pages) { return 0; }
  converted = SequelConvertLevel(pages, size, game, anim, converted_size);
  free(pages);
  return converted;
}
