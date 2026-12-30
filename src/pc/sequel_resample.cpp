/*
 * crash 2 and 3 textures crash 1 has no region for, redrawn on pages of their model's own. see sequel_resample.h
 */
#include "sequel_resample.h"
#include <stdlib.h>
#include <string.h>
#include <SDL2/SDL.h>
#include "gfx/uvmap.h"

#define ROW_BYTES         512
#define PAGE_ROWS         128
#define BLOCK_BYTES       4
#define BLOCK_LINES       4
#define SEGMENT_BLOCKS    32
#define SIDE_SMALLEST     4  /* a region's sides, in texels */
#define SIDE_LARGEST      64
#define REGION_SIZES      5
#define REGION_ORDERS     24 /* the orders a region's corners can be in */
#define PALETTE_BYTES     32 /* 16 colours, 2 bytes each */
#define PALETTES_A_ROW    16
#define PAGE_NAMES_A_GAME 10 /* a page's name's last letter: its game's tens, then which it is */

eid_t SequelOwnPageName(eid_t model, int game, int idx) {
  return (model & ~(0x3Fu << 1)) | ((uint32_t)(game * PAGE_NAMES_A_GAME + idx) << 1);
}

static int BlockTexels(int color_mode) { return 2 << (2 - color_mode); }

static int Texel(const uint8_t *data, int color_mode, int x, int y) {
  const uint8_t *row;

  row = data + y*ROW_BYTES;
  switch (color_mode) {
  case 0:  return x & 1 ? row[x/2] >> 4 : row[x/2] & 0xF;
  case 1:  return row[x];
  default: return row[2*x] | (row[2*x + 1] << 8);
  }
}

static void PutTexel(uint8_t *data, int color_mode, int x, int y, int texel) {
  uint8_t *row;

  row = data + y*ROW_BYTES;
  switch (color_mode) {
  case 0:
    row[x/2] = x & 1 ? (row[x/2] & 0xF) | (texel << 4) : (row[x/2] & 0xF0) | texel;
    break;
  case 1:
    row[x] = texel;
    break;
  default:
    row[2*x] = texel & 0xFF;
    row[2*x + 1] = texel >> 8;
  }
}

static int ReadPoints(const tpage *from, const uint8_t *texture, const int uv_points[3], sequel_points *p) {
  const uint8_t *point;
  int k;

  if (SequelColourMode(texture) > SEQUEL_COLOUR_MODE_MOST || SequelSegment(texture) >= SEQUEL_SEGMENTS
    || SequelPaletteRow(texture) >= SEQUEL_PALETTE_ROWS) { return 0; }
  memset(p, 0, sizeof(*p));
  p->data = from->data;
  p->color_mode = SequelColourMode(texture);
  p->palette = from->data + SequelPaletteRow(texture)*ROW_BYTES;
  if (p->color_mode == 0) { p->palette += SequelPaletteColumn(texture)*PALETTE_BYTES; }
  for (k=0;k<3;k++) {
    point = SequelTexturePoint(texture, uv_points[k]);
    p->x[k] = SequelSegment(texture) * SEGMENT_BLOCKS * BlockTexels(p->color_mode) + point[0];
    p->y[k] = point[1];
  }
  return 1;
}

static void Bounds(const int at[3], int *low, int *high) {
  *low = SDL_min(at[0], SDL_min(at[1], at[2]));
  *high = SDL_max(at[0], SDL_max(at[1], at[2]));
}

/* the order of a region's corners, as crash 1's table numbers them, that three corners of a box are in; -1 if they
   aren't three of its corners */
static int BoxOrder(const sequel_points *p) {
  int left, right, top, bottom, order, k;

  Bounds(p->x, &left, &right);
  Bounds(p->y, &top, &bottom);
  if (left == right || top == bottom) { return -1; }
  for (order=0;order<REGION_ORDERS;order++) {
    const quad28_t &corners = uv_map[order * REGION_SIZES * REGION_SIZES];

    for (k=0;k<3 && p->x[k] == (corners[k].x ? right : left) && p->y[k] == (corners[k].y ? bottom : top);k++);
    if (k == 3) { return order; }
  }
  return -1;
}

/* the whole box, so that both halves of a square are drawn from one place */
static void WholeBox(sequel_points *p) {
  int left, right, top, bottom;

  Bounds(p->x, &left, &right);
  Bounds(p->y, &top, &bottom);
  p->x[0] = p->x[2] = left;
  p->x[1] = right;
  p->y[0] = p->y[1] = top;
  p->y[2] = bottom;
}

#define SHRUNK_MOST(side) ((side) + (side) / 4) /* texels a side of side can show, a few shrunk away */

/* the region size for an edge, as crash 1 numbers them: the longer way along it, or the largest */
static int EdgeSize(const sequel_points *p, int to) {
  int texels, size;

  texels = SDL_max(abs(p->x[to] - p->x[0]), abs(p->y[to] - p->y[0])) + 1;
  for (size=0;size<REGION_SIZES-1 && SHRUNK_MOST(SIDE_SMALLEST << size) < texels;size++);
  return size;
}

static int StartPage(sequel_own_pages *own) {
  sequel_own_page *page;

  if (own->count == SEQUEL_OWN_PAGES_MAX) { return 0; }
  page = &own->pages[own->count];
  memset(page, 0, sizeof(*page));
  if (!(page->page = (tpage*)calloc(1, PAGE_SIZE))) { return 0; }
  page->page->magic = MAGIC_PAGE;
  page->page->type = TEXTURE_PAGE_TYPE;
  page->page->eid = SequelOwnPageName(own->model, own->game, own->count);
  memset(page->taken[0], 1, sizeof(page->taken[0])); /* the header's row: only palettes */
  page->palette_taken[0][0] = 1;
  own->count++;
  return 1;
}

static int BlocksFree(const sequel_own_page *page, int x, int y, int across, int down) {
  int i, j;

  for (j=y;j<y+down;j++) {
    for (i=x;i<x+across;i++) {
      if (page->taken[j][i]) { return 0; }
    }
  }
  return 1;
}

static void SetTaken(sequel_own_page *page, int x, int y, int across, int down, int taken) {
  int j;

  for (j=y;j<y+down;j++)
    memset(&page->taken[j][x], taken, across);
}

/* room for a region, from the page's bottom up: palettes come from its top down */
static int FindBlocks(const sequel_own_page *page, int across, int down, int *x, int *y) {
  for (*y=SEQUEL_BLOCK_ROWS-down;*y>=0;(*y)--) {
    for (*x=0;*x+across<=SEQUEL_BLOCKS_ACROSS;(*x)++) {
      if (BlocksFree(page, *x, *y, across, down)) { return 1; }
    }
  }
  return 0;
}

static int PaletteWidth(int color_mode) { return color_mode ? PALETTES_A_ROW : 1; }

static uint8_t *PaletteAt(tpage *page, int column, int row) {
  return page->data + row*ROW_BYTES + column*PALETTE_BYTES;
}

static int PaletteFree(const sequel_own_page *page, int column, int row, int width) {
  int i;

  for (i=0;i<width;i++) {
    if (page->palette_taken[row][column + i]) { return 0; }
  }
  return 1;
}

static int IsPaletteBlockRow(const sequel_own_page *page, int row) {
  int line, column;

  for (line=0;line<BLOCK_LINES;line++) {
    for (column=0;column<PALETTES_A_ROW;column++) {
      if (page->palette_taken[row*BLOCK_LINES + line][column]) { return 1; }
    }
  }
  return 0;
}

/* the same palette already there, or room for it: 16 colours, or a row of 256 */
static int FindPalette(sequel_own_page *page, const uint8_t *palette, int width, int *column, int *row) {
  int block;

  for (*row=0;*row<PAGE_ROWS;(*row)++) {
    block = *row / BLOCK_LINES;
    if (!IsPaletteBlockRow(page, block) && !BlocksFree(page, 0, block, SEQUEL_BLOCKS_ACROSS, 1)) { return 0; }
    for (*column=0;*column+width<=PALETTES_A_ROW;(*column)+=width) {
      if (PaletteFree(page, *column, *row, width)) { return 1; }
      if ((*row || *column) && !memcmp(PaletteAt(page->page, *column, *row), palette, width*PALETTE_BYTES)) {
        return 1;
      }
    }
  }
  return 0;
}

static int PlacePalette(sequel_own_page *page, const uint8_t *palette, texinfo *info) {
  int column, row, width;

  if (info->color_mode == SEQUEL_COLOUR_MODE_MOST) { return 1; } /* its texels are their own colours */
  width = PaletteWidth(info->color_mode);
  if (!FindPalette(page, palette, width, &column, &row)) { return 0; }
  memcpy(PaletteAt(page->page, column, row), palette, width*PALETTE_BYTES);
  memset(&page->palette_taken[row][column], 1, width);
  SetTaken(page, 0, row / BLOCK_LINES, SEQUEL_BLOCKS_ACROSS, 1, 1);
  info->clut_x = column;
  info->clut_y = row;
  return 1;
}

static int Along(const int at[3], int a, int b, int width, int height) {
  float place;

  place = at[0] + (float)(at[1] - at[0]) * a / (width - 1) + (float)(at[2] - at[0]) * b / (height - 1);
  return (int)SDL_floorf(place + 0.5f);
}

/* each texel of the region from where it is between the three points: the region's first corner, its right and its
   bottom */
static void DrawRegion(const sequel_points *p, uint8_t *data, int left, int top, int width, int height) {
  int a, b, x, y;

  for (b=0;b<height;b++) {
    for (a=0;a<width;a++) {
      x = SDL_clamp(Along(p->x, a, b, width, height), 0, SEQUEL_BLOCKS_ACROSS*BlockTexels(p->color_mode) - 1);
      y = SDL_clamp(Along(p->y, a, b, width, height), 0, PAGE_ROWS - 1);
      PutTexel(data, p->color_mode, left + a, top + b, Texel(p->data, p->color_mode, x, y));
    }
  }
}

static int PlaceOnPage(sequel_own_page *page, const sequel_points *p, texinfo *info) {
  int across, down, x, y, wide, tall;

  wide = SIDE_SMALLEST << EdgeSize(p, 1);
  tall = SIDE_SMALLEST << EdgeSize(p, 2);
  across = (wide + BlockTexels(p->color_mode) - 1) / BlockTexels(p->color_mode);
  down = tall / BLOCK_LINES;
  if (!FindBlocks(page, across, down, &x, &y)) { return 0; }
  SetTaken(page, x, y, across, down, 1); /* first, so its palette isn't put there */
  if (!PlacePalette(page, p->palette, info)) {
    SetTaken(page, x, y, across, down, 0);
    return 0;
  }
  DrawRegion(p, page->page->data, x*BlockTexels(p->color_mode), y*BLOCK_LINES, wide, tall);
  info->segment = x / SEGMENT_BLOCKS;
  info->offs_x = x % SEGMENT_BLOCKS;
  info->offs_y = y;
  info->uv_idx = EdgeSize(p, 1) + EdgeSize(p, 2)*REGION_SIZES; /* corners top left, top right, bottom left */
  info->tpage = page->page->eid;
  return 1;
}

static int PlaceOnAnyPage(sequel_own_pages *own, const sequel_points *p, texinfo *place) {
  int i;

  for (i=0;i<own->count;i++) {
    if (PlaceOnPage(&own->pages[i], p, place)) { return 1; }
  }
  return StartPage(own) && PlaceOnPage(&own->pages[own->count - 1], p, place);
}

/* where the points are on the model's own pages, put there the first time */
static int PlaceOf(sequel_own_pages *own, const sequel_points *p, texinfo *place) {
  int i;

  for (i=0;i<own->placed_count;i++) {
    if (!memcmp(&own->placed[i].points, p, sizeof(*p))) {
      *place = own->placed[i].place;
      return 1;
    }
  }
  memset(place, 0, sizeof(*place));
  place->t1 = place->t2 = place->t3 = SEQUEL_TINT;
  place->type = 1;
  place->color_mode = p->color_mode;
  if (!PlaceOnAnyPage(own, p, place)) { return 0; }
  if (own->placed_count < SEQUEL_RESAMPLED_MAX) {
    own->placed[own->placed_count].points = *p;
    own->placed[own->placed_count++].place = *place;
  }
  return 1;
}

/* the triangle's texture, from its page, on one of its model's own: 0 if it's broken, or there's no room left */
int SequelResample(sequel_own_pages *own, const tpage *from, const sequel_model *model, const sequel_triangle *tri,
  texinfo *info) {
  const uint8_t *texture;
  sequel_points p;
  int order;

  texture = model->textures + tri->texture * SEQUEL_TEXTURE_SIZE;
  if (!ReadPoints(from, texture, tri->uv_points, &p)) { return 0; }
  order = BoxOrder(&p);
  if (order >= 0) { WholeBox(&p); }
  if (!PlaceOf(own, &p, info)) { return 0; }
  if (order > 0) { info->uv_idx += order * REGION_SIZES * REGION_SIZES; }
  info->no_cull = tri->two_sided;
  info->semi_trans = SequelBlending(texture);
  return 1;
}

void SequelFreeOwnPages(sequel_own_pages *own) {
  int i;

  for (i=0;i<own->count;i++)
    free(own->pages[i].page);
  own->count = 0;
}
