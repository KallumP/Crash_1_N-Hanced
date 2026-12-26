/*
 * a model drawn outside the game. see preview.h
 */
#include <SDL2/SDL.h>
#include "preview.h"
#include "gfx/uvmap.h"
#include "formats/cvtx.h"

#define PREVIEW_AMBIENT 0.6f /* the share of a lit polygon's colour it has facing away from the light */

static const svtx_vertex *Corner(const svtx_frame *frame, uint16_t offset) {
  return reinterpret_cast<const svtx_vertex*>(reinterpret_cast<const uint8_t*>(frame->vertices) + offset);
}

/* a lit corner's share of its polygon's colour: the light comes from in front (along z) */
static float Lit(const svtx_vertex *v) {
  float nx, ny, nz, length, facing;

  nx = v->normal_x; ny = v->normal_y; nz = v->normal_z;
  length = SDL_sqrtf(nx*nx + ny*ny + nz*nz);
  facing = length > 0 ? nz / length : 0;
  return PREVIEW_AMBIENT + (1 - PREVIEW_AMBIENT) * (facing > 0 ? facing : 0);
}

/* where a texture region's corners are in its page: as the game's TextureRegion finds them */
static void PageCorners(const tgeo_texinfo *info, preview_tri *tri) {
  int pixels_a_word, k;
  float x, y;

  pixels_a_word = 2 << (2 - info->color_mode);
  x = (float)((info->segment*32 + info->offs_x) * pixels_a_word);
  y = (float)(info->offs_y * 4);
  for (k=0;k<3;k++) {
    tri->uv[k][0] = x + uv_map[info->uv_idx][k].x;
    tri->uv[k][1] = y + uv_map[info->uv_idx][k].y;
  }
  tri->page.tpage = info->tpage;
  tri->page.color_mode = info->color_mode;
  tri->page.clut_x = info->clut_x;
  tri->page.clut_y = info->clut_y;
  tri->page.semi_trans = info->semi_trans;
}

/* a coloured vertex's colour tinted by its polygon's, as the game's SwTransformCvtx tints it: a tint up to 127 a share
   of the colour, one below 0 a share of white */
static uint8_t Tinted(int8_t tint, uint8_t colour) {
  int t;

  t = tint;
  if (t >= 0) { return (uint8_t)(t * colour / 128); }
  return (uint8_t)SDL_min(((128 + t) * 255 + (-t - 1) * colour) / 128, 255);
}

static void Coloured(const tgeo_texinfo *info, const svtx_vertex *corner, uint8_t rgb[3]) {
  const cvtx_vertex *v;

  v = reinterpret_cast<const cvtx_vertex*>(corner);
  rgb[0] = Tinted(info->t1, v->r);
  rgb[1] = Tinted(info->t2, v->g);
  rgb[2] = Tinted(info->t3, v->b);
}

static void Triangle(const tgeo_header *header, const tgeo_polygon *poly, const svtx_frame *frame, int coloured,
  preview_tri *tri) {
  const tgeo_texinfo *info;
  const svtx_vertex *corners[3];
  float shade;
  int k;

  memset(tri, 0, sizeof(*tri));
  info = reinterpret_cast<const tgeo_texinfo*>(&reinterpret_cast<const uint32_t*>(header->texinfos)[poly->texinfo_idx]);
  corners[0] = Corner(frame, poly->a_idx);
  corners[1] = Corner(frame, poly->b_idx);
  corners[2] = Corner(frame, poly->c_idx);
  for (k=0;k<3;k++) {
    tri->pos[k][0] = (float)(frame->x - 128 + corners[k]->x) * header->scale_x;
    tri->pos[k][1] = (float)(frame->y - 128 + corners[k]->y) * header->scale_y;
    tri->pos[k][2] = (float)(frame->z - 128 + corners[k]->z) * header->scale_z;
    if (coloured) {
      Coloured(info, corners[k], tri->rgb[k]);
      continue;
    }
    shade = poly->is_flat_shaded ? 1 : Lit(corners[k]);
    tri->rgb[k][0] = (uint8_t)(info->r * shade + 0.5f);
    tri->rgb[k][1] = (uint8_t)(info->g * shade + 0.5f);
    tri->rgb[k][2] = (uint8_t)(info->b * shade + 0.5f);
  }
  tri->textured = info->type == 1;
  if (tri->textured) { PageCorners(info, tri); }
}

/* a frame of a model as up to most triangles, one a polygon; how many. a coloured frame (of a coloured animation:
   the gems) has colours where a frame has normals */
int PreviewTriangles(const tgeo_header *header, const tgeo_polygon *polys, const svtx_frame *frame,
  int coloured, preview_tri *tris, int most) {
  int i, count;

  count = (int)header->poly_count < most ? (int)header->poly_count : most;
  for (i=0;i<count;i++)
    Triangle(header, &polys[i], frame, coloured, &tris[i]);
  return count;
}

static void SpriteCorner(const texinfo2 *info, int corner, float x, float y, float half_w, float half_h,
  preview_tri *tri, int k) {
  const vec28 *at;

  at = &uv_map[info->uv_idx][corner];
  tri->uv[k][0] = x + at->x;
  tri->uv[k][1] = y + at->y;
  tri->pos[k][0] = at->x - half_w;
  tri->pos[k][1] = half_h - at->y;
  tri->rgb[k][0] = info->r;
  tri->rgb[k][1] = info->g;
  tri->rgb[k][2] = info->b;
}

/* a sprite's frame as a square of its texture region, in two triangles: its middle at 0, its top up, a pixel a unit */
int PreviewSprite(const texinfo2 *info, eid_t tpage, preview_tri tris[2]) {
  static const int halves[2][3] = { { 0, 1, 2 }, { 1, 3, 2 } }; /* top left, top right, bottom left; bottom right */
  float x, y, half_w, half_h;
  int i, k;

  x = (float)((info->segment*32 + info->offs_x) * (2 << (2 - info->color_mode)));
  y = (float)(info->offs_y * 4);
  half_w = uv_map[info->uv_idx][3].x / 2.0f;
  half_h = uv_map[info->uv_idx][3].y / 2.0f;
  for (i=0;i<2;i++) {
    memset(&tris[i], 0, sizeof(tris[i]));
    for (k=0;k<3;k++)
      SpriteCorner(info, halves[i][k], x, y, half_w, half_h, &tris[i], k);
    tris[i].textured = 1;
    tris[i].page.tpage = tpage;
    tris[i].page.color_mode = info->color_mode;
    tris[i].page.clut_x = info->clut_x;
    tris[i].page.clut_y = info->clut_y;
    tris[i].page.semi_trans = info->semi_trans;
  }
  return 2;
}

/* the middle of the triangles' corners (the middle of their bounds), and their bounds' diagonal: the most across
   the model is however it's turned */
preview_view PreviewFit(const preview_tri *tris, int count) {
  preview_view view;
  float low[3], high[3];
  int i, k, axis;

  memset(&view, 0, sizeof(view));
  if (count <= 0) { return view; }
  for (axis=0;axis<3;axis++)
    low[axis] = high[axis] = tris[0].pos[0][axis];
  for (i=0;i<count;i++) {
    for (k=0;k<3;k++) {
      for (axis=0;axis<3;axis++) {
        low[axis] = SDL_min(low[axis], tris[i].pos[k][axis]);
        high[axis] = SDL_max(high[axis], tris[i].pos[k][axis]);
      }
    }
  }
  for (axis=0;axis<3;axis++) {
    view.middle[axis] = (low[axis] + high[axis]) / 2;
    view.side += (high[axis] - low[axis]) * (high[axis] - low[axis]);
  }
  view.side = SDL_sqrtf(view.side);
  return view;
}

static float Radians(uint32_t angle) {
  return (float)(angle & 0xFFF) * 2 * 3.14159265f / 0x1000;
}

/* a corner in the preview: about the model's middle, fitted (PREVIEW_FILL), turned upright as the game turns models
   (0x1000 a full turn), then leant (its top towards the viewer, along z) */
void PreviewViewPoint(const preview_view *view, const float pos[3], uint32_t turn, uint32_t lean, float out[3]) {
  float scale, x, y, z, angle, c, s;

  scale = view->side > 0 ? PREVIEW_FILL / view->side : 0;
  x = (pos[0] - view->middle[0]) * scale;
  y = (pos[1] - view->middle[1]) * scale;
  z = (pos[2] - view->middle[2]) * scale;
  angle = Radians(turn);
  c = SDL_cosf(angle);
  s = SDL_sinf(angle);
  out[0] = x*c + z*s;
  z = z*c - x*s;
  angle = Radians(lean);
  c = SDL_cosf(angle);
  s = SDL_sinf(angle);
  out[1] = y*c - z*s;
  out[2] = y*s + z*c;
}
