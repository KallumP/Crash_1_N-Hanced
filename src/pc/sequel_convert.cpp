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
#include "standin.h"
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

/* a texture record's fields */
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
#define FRAME_VERTICES_MAX  4096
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

static int CornerOf(converted_model *c, int vertex, int colour) {
  int i;

  for (i=0;i<c->corner_count;i++) {
    if (c->corners[i].vertex == vertex && c->corners[i].colour == colour) { return i; }
  }
  if (c->corner_count == CORNERS_MAX) { return -1; }
  c->corners[i].vertex = vertex;
  c->corners[i].colour = colour;
  c->vertices_needed = SDL_max(c->vertices_needed, vertex + 1);
  return c->corner_count++;
}

static int InfoOf(converted_model *c, const texinfo *info) {
  int i;

  for (i=0;i<c->info_count;i++) {
    if (!memcmp(&c->infos[i], info, sizeof(*info))) { return i; }
  }
  c->infos[i] = *info;
  return c->info_count++;
}

/* crash 1's polygons wind the other way round, as its up and depth are crash 2 and 3's swapped */
static sequel_triangle Rewound(const sequel_triangle *tri) {
  sequel_triangle rewound;

  rewound = *tri;
  rewound.uv_points[1] = tri->uv_points[2];
  rewound.uv_points[2] = tri->uv_points[1];
  return rewound;
}

/* 0 if the model's broken; a triangle crash 1 can't draw the texture of is left out */
static int AddTriangle(converted_model *c, const sequel_triangle *tri) {
  sequel_triangle rewound;
  tgeo_polygon *poly;
  texinfo info;
  int corners[3], k;

  rewound = Rewound(tri);
  if (!SequelTexinfo(&c->sequel, &rewound, &info)) { return 1; }
  if (info.type) { info.tpage = SequelPageName(info.tpage, c->game); }
  for (k=0;k<3;k++) {
    if (tri->colours[k] >= c->sequel.colour_count) { return 0; }
    if ((corners[k] = CornerOf(c, tri->vertices[k], tri->colours[k])) < 0) { return 0; }
  }
  poly = &c->polys[c->poly_count++];
  memset(poly, 0, sizeof(*poly));
  poly->a_idx = corners[0] * sizeof(cvtx_vertex);
  poly->b_idx = corners[2] * sizeof(cvtx_vertex);
  poly->c_idx = corners[1] * sizeof(cvtx_vertex);
  poly->texinfo_idx = InfoOf(c, &info) * (sizeof(texinfo) / sizeof(uint32_t));
  return 1;
}

static int ConvertTriangles(converted_model *c) {
  sequel_triangle *tris;
  int i, count, ok;

  if (!(tris = (sequel_triangle*)malloc((TRIANGLES_MAX + 1) * sizeof(*tris)))) { return 0; }
  count = SequelTriangles(&c->sequel, tris, TRIANGLES_MAX + 1);
  ok = count > 0 && count <= TRIANGLES_MAX;
  for (i=0;i<count && ok;i++)
    ok = AddTriangle(c, &tris[i]);
  free(tris);
  return ok;
}

static converted_model *ConvertModel(uint8_t *pages, size_t size, int game, eid_t name) {
  converted_model *c;
  entry *en;

  en = BorrowFindEntry(pages, size, name);
  if (!en || en->type != SEQUEL_MODEL_TYPE) { return 0; }
  if (!(c = (converted_model*)calloc(1, sizeof(*c)))) { return 0; }
  c->game = game;
  if (!SequelReadModel(en, (size_t)(pages + size - (uint8_t*)en), &c->sequel) || !ConvertTriangles(c)) {
    free(c);
    return 0;
  }
  return c;
}

static uint8_t *Grow(pages_out *out, size_t more) {
  uint8_t *grown;

  if (!(grown = (uint8_t*)realloc(out->data, out->size + more))) { return 0; }
  memset(grown + out->size, 0, more);
  out->data = grown;
  out->size += more;
  return grown + out->size - more;
}

/* a page, or as many as it needs, of one entry: its first item first long, each other rest */
static entry *NewEntry(pages_out *out, eid_t eid, int type, int count, size_t first, size_t rest) {
  size_t head, pages;
  uint8_t *at;
  page *pg;
  entry *en;
  int i;

  head = sizeof(entry) + (count + 1) * sizeof(uint32_t);
  pages = (PAGE_HEADER + head + first + (count - 1) * rest + PAGE_SIZE - 1) / PAGE_SIZE;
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
    en->item_offsets[i + 1] = en->item_offsets[i] + (i ? rest : first);
  return en;
}

static int PutModel(pages_out *out, const converted_model *c, eid_t name) {
  tgeo_header *header;
  entry *en;
  int32_t times;

  en = NewEntry(out, name, SEQUEL_CONVERTED_MODEL_TYPE, 2, sizeof(tgeo_header) + c->info_count * sizeof(texinfo),
    c->poly_count * sizeof(tgeo_polygon));
  if (!en) { return 0; }
  header = (tgeo_header*)((uint8_t*)en + en->item_offsets[0]);
  times = c->game == STANDIN_CRASH_3 ? CRASH_3_SCALE : 1;
  header->poly_count = c->poly_count;
  header->scale_x = c->sequel.scale[0] * times;
  header->scale_y = c->sequel.scale[1] * times;
  header->scale_z = c->sequel.scale[2] * times;
  header->texinfo_count = c->info_count;
  memcpy(header->texinfos, c->infos, c->info_count * sizeof(texinfo));
  memcpy((uint8_t*)en + en->item_offsets[1], c->polys, c->poly_count * sizeof(tgeo_polygon));
  return 1;
}

static void PutPages(pages_out *out, uint8_t *pages, size_t size, const converted_model *c) {
  tpage *found, *copy;
  int i;

  for (i=0;i<c->sequel.page_count;i++) {
    found = BorrowFindTexturePage(pages, size, c->sequel.pages[i]);
    if (!found || !(copy = (tpage*)Grow(out, PAGE_SIZE))) { continue; }
    memcpy(copy, found, PAGE_SIZE);
    copy->eid = SequelPageName(found->eid, c->game);
  }
}

/* an animation's own frames: each one's place, and the vertices its model's triangles need */
typedef struct {
  int count;
  int16_t (*places)[3];
  sequel_vertex *vertices;
} own_frames;

static sequel_vertex scratch[FRAME_VERTICES_MAX];

static int ReadFrames(const entry *anim, size_t room, const converted_model *c, own_frames *own) {
  const uint8_t *frame;
  size_t frame_size;
  int i, count;

  own->places = 0;
  own->vertices = 0;
  if (!BorrowItemsFit(anim, room)) { return 0; }
  own->count = anim->item_count;
  own->places = (int16_t(*)[3])malloc(own->count * sizeof(*own->places));
  own->vertices = (sequel_vertex*)malloc(own->count * c->vertices_needed * sizeof(sequel_vertex) + 1);
  if (!own->places || !own->vertices || own->count < 1) { return 0; }
  for (i=0;i<own->count;i++) {
    frame = (const uint8_t*)anim + anim->item_offsets[i];
    frame_size = anim->item_offsets[i + 1] - anim->item_offsets[i];
    count = SequelFrameVertices(frame, frame_size, c->game, &c->sequel, own->places[i], scratch, FRAME_VERTICES_MAX);
    if (count < c->vertices_needed) { return 0; }
    memcpy(&own->vertices[i * c->vertices_needed], scratch, c->vertices_needed * sizeof(sequel_vertex));
  }
  return 1;
}

static int32_t Place(int16_t first, int16_t second, int game) {
  return PLACE_MIDDLE + ((first + second) >> (game == STANDIN_CRASH_3 ? 6 : 3));
}

/* halfway between two of its own frames, which can be the same one */
static void PutFrame(cvtx_frame *frame, const converted_model *c, eid_t model, const own_frames *own, int a, int b) {
  const sequel_vertex *va, *vb;
  const uint8_t *colour;
  cvtx_vertex *v;
  int i;

  frame->length = c->corner_count;
  frame->tgeo = model;
  frame->x = Place(own->places[a][0], own->places[b][0], c->game);
  frame->y = Place(own->places[a][1], own->places[b][1], c->game);
  frame->z = Place(own->places[a][2], own->places[b][2], c->game);
  for (i=0;i<c->corner_count;i++) {
    va = &own->vertices[a * c->vertices_needed + c->corners[i].vertex];
    vb = &own->vertices[b * c->vertices_needed + c->corners[i].vertex];
    colour = c->sequel.colours + c->corners[i].colour * 4;
    v = &frame->vertices[i];
    v->x = (va->x + vb->x) / 2;
    v->y = (va->z + vb->z) / 2;
    v->z = (va->y + vb->y) / 2;
    v->r = colour[0]; v->g = colour[1]; v->b = colour[2];
  }
}

/* the middle of its vertices, across (axis 0) or in depth (2), about its model's middle */
static int32_t Middle(const cvtx_frame *frame, int axis) {
  int32_t at, low, high;
  uint32_t i;

  low = INT32_MAX; high = INT32_MIN;
  for (i=0;i<frame->length;i++) {
    at = axis ? frame->vertices[i].z : frame->vertices[i].x;
    low = SDL_min(low, at); high = SDL_max(high, at);
  }
  return (axis ? frame->z : frame->x) - PLACE_MIDDLE + (low + high) / 2;
}

/* each frame moved the same, its first centred: each animation is placed where it is in its own scene */
static void CentreFrames(entry *en) {
  cvtx_frame *frame;
  int32_t across, depth;
  int f;

  frame = (cvtx_frame*)((uint8_t*)en + en->item_offsets[0]);
  if (!frame->length) { return; }
  across = Middle(frame, 0);
  depth = Middle(frame, 2);
  for (f=0;f<en->item_count;f++) {
    frame = (cvtx_frame*)((uint8_t*)en + en->item_offsets[f]);
    frame->x -= across;
    frame->z -= depth;
  }
}

/* each frame its group shows: an interpolated group's every other one halfway between two of its own */
static int PutFrames(pages_out *out, const converted_model *c, eid_t model, eid_t name, const own_frames *own,
  const sequel_frame_group *group) {
  size_t frame_size;
  entry *en;
  int f, a, b;

  frame_size = (sizeof(cvtx_frame) + c->corner_count * sizeof(cvtx_vertex) + 3) / 4 * 4;
  if (group->frame_count < 1 || group->frame_count >= BORROW_LONG_ENTRY_ITEMS_MAX) { return 0; }
  en = NewEntry(out, name, STANDIN_COLOURED_ANIM_TYPE, group->frame_count, frame_size, frame_size);
  if (!en) { return 0; }
  for (f=0;f<group->frame_count;f++) {
    a = SDL_min(group->interpolated ? f / 2 : f, own->count - 1);
    b = SDL_min(group->interpolated ? (f + 1) / 2 : f, own->count - 1);
    PutFrame((cvtx_frame*)((uint8_t*)en + en->item_offsets[f]), c, model, own, a, b);
  }
  CentreFrames(en);
  return 1;
}

static int PutAnim(pages_out *out, const converted_model *c, eid_t model, const entry *anim, size_t room,
  const sequel_frame_group *group) {
  own_frames own;
  int put;

  put = ReadFrames(anim, room, c, &own) && PutFrames(out, c, model, anim->eid, &own, group);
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
} anims_out;

/* the animation's group, its model named by its first frame if crash 2's; 0 if it has none */
static int GroupOf(const anims_out *a, const entry *anim, size_t room, sequel_frame_group *group) {
  int i;

  for (i=0;i<a->group_count && a->groups[i].anim != anim->eid;i++);
  if (i == a->group_count) { return 0; }
  *group = a->groups[i];
  if (a->model->game == STANDIN_CRASH_3) { return 1; }
  if (!BorrowItemsFit(anim, room) || anim->item_count < 1) { return 0; }
  group->model = SequelFrameModel((const uint8_t*)anim + anim->item_offsets[0],
    anim->item_offsets[1] - anim->item_offsets[0]);
  return 1;
}

static void PutPageAnims(pages_out *out, const page *pg, anims_out *a) {
  sequel_frame_group group;
  const entry *en;
  size_t room;
  uint32_t i;

  for (i=0;i<pg->entry_count && i<PAGE_ENTRIES_MAX;i++) {
    en = BorrowPageEntry(pg, i, sizeof(entry) + 2 * sizeof(uint32_t));
    if (!en || en->magic != MAGIC_ENTRY || en->type != SEQUEL_ANIM_TYPE) { continue; }
    room = BorrowPageBytes(pg) - pg->entry_offsets[i];
    if (!GroupOf(a, en, room, &group) || group.model != a->model_name) { continue; }
    if (PutAnim(out, a->model, a->model_name, en, room, &group) && en->eid == a->chosen)
      a->chosen_put = 1;
  }
}

/* every animation of the model: 0 if the chosen one isn't among them */
static int PutAnims(pages_out *out, anims_out *a) {
  const page *pg;
  size_t at;

  for (at=0;(pg = BorrowNextPage(a->pages, a->size, &at));) {
    if (BorrowIsEntryPage(pg))
      PutPageAnims(out, pg, a);
  }
  return a->chosen_put;
}

/* the chosen animation's level in crash 1's formats, malloced; 0 if its model or it can't be converted */
uint8_t *SequelConvertLevel(uint8_t *pages, size_t size, int game, eid_t anim, size_t *converted_size) {
  sequel_frame_group group;
  converted_model *c;
  pages_out out = { 0, 0 };
  anims_out a;
  int ok;

  if (!SequelFrameGroup(pages, size, game, anim, &group)) { return 0; }
  if (!(c = ConvertModel(pages, size, game, group.model))) { return 0; }
  a.pages = pages; a.size = size; a.model = c; a.model_name = group.model; a.chosen = anim; a.chosen_put = 0;
  a.groups = (sequel_frame_group*)malloc(GROUPS_MAX * sizeof(*a.groups));
  a.group_count = a.groups ? SequelFrameGroups(pages, size, game, a.groups, GROUPS_MAX) : 0;
  PutPages(&out, pages, size, c);
  ok = a.groups && PutModel(&out, c, group.model) && PutAnims(&out, &a);
  free(a.groups);
  free(c);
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
