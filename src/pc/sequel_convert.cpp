/*
 * a crash 2 or 3 model in crash 1's formats. see sequel_convert.h
 */
#include "sequel_convert.h"
#include <stdlib.h>
#include <string.h>
#include <SDL2/SDL.h>
#include "gfx/uvmap.h"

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

uint8_t *SequelConvertLevel(uint8_t *pages, size_t size, int game, eid_t anim, size_t *converted_size) {
  (void)pages; (void)size; (void)game; (void)anim; (void)converted_size;
  return 0;
}
