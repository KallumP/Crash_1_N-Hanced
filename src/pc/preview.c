/*
 * a model drawn outside the game. see preview.h
 */
#include <SDL2/SDL.h>
#include "preview.h"
#include "gfx/uvmap.h"

#define PREVIEW_AMBIENT 0.6f /* the share of a lit polygon's colour it has facing away from the light */

static const svtx_vertex *Corner(const svtx_frame *frame, uint16_t offset) {
  return (const svtx_vertex*)((const uint8_t*)frame->vertices + offset);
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

static void Triangle(const tgeo_header *header, const tgeo_polygon *poly, const svtx_frame *frame, preview_tri *tri) {
  const tgeo_texinfo *info;
  const svtx_vertex *corners[3];
  float shade;
  int k;

  memset(tri, 0, sizeof(*tri));
  info = (const tgeo_texinfo*)&((const uint32_t*)header->texinfos)[poly->texinfo_idx];
  corners[0] = Corner(frame, poly->a_idx);
  corners[1] = Corner(frame, poly->b_idx);
  corners[2] = Corner(frame, poly->c_idx);
  for (k=0;k<3;k++) {
    tri->pos[k][0] = (float)(frame->x - 128 + corners[k]->x);
    tri->pos[k][1] = (float)(frame->y - 128 + corners[k]->y);
    tri->pos[k][2] = (float)(frame->z - 128 + corners[k]->z);
    shade = poly->is_flat_shaded ? 1 : Lit(corners[k]);
    tri->rgb[k][0] = (uint8_t)(info->r * shade + 0.5f);
    tri->rgb[k][1] = (uint8_t)(info->g * shade + 0.5f);
    tri->rgb[k][2] = (uint8_t)(info->b * shade + 0.5f);
  }
  tri->textured = info->type == 1;
  if (tri->textured) { PageCorners(info, tri); }
}

/* a frame of a model as up to most triangles, one a polygon; how many */
int PreviewTriangles(const tgeo_header *header, const tgeo_polygon *polys, const svtx_frame *frame,
  int coloured, preview_tri *tris, int most) {
  int i, count;

  count = (int)header->poly_count < most ? (int)header->poly_count : most;
  for (i=0;i<count;i++)
    Triangle(header, &polys[i], frame, &tris[i]);
  return count;
}

/* the middle of the triangles' corners (the middle of their bounds) and the biggest of their sides */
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
    view.side = SDL_max(view.side, high[axis] - low[axis]);
  }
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
