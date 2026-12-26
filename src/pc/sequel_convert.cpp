/*
 * a crash 2 or 3 model in crash 1's formats. see sequel_convert.h
 */
#include "sequel_convert.h"
#include <stdlib.h>
#include <string.h>

#define SEGMENTS       4
#define PALETTE_ROWS   128
#define COLOUR_MODE_MOST 2 /* 4-, 8- or 16-bit; 3 names none */
#define SOLID          3  /* as crash 1 blends a polygon: not at all */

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
  return info->color_mode <= COLOUR_MODE_MOST;
}
