/*
 * a player's shadow outlined while he's in the air. see shadow_outline.h
 */
#include <string.h>
#include <SDL2/SDL.h>
#include "shadow_outline.h"

/* whether a shadow (an object of code's) is outlined: a player's, with the setting on */
int ShadowOutlined(int setting_on, const char *code, int of_player) {
  return setting_on && of_player && strcmp(code, SHADOW_OUTLINE_CODE) == 0;
}

static void Corners(tgeo_polygon *poly, int a, int b, int c) {
  memset(poly, 0, sizeof(*poly));
  poly->a_idx = a * sizeof(svtx_vertex);
  poly->b_idx = b * sizeof(svtx_vertex);
  poly->c_idx = c * sizeof(svtx_vertex);
  poly->is_flat_shaded = 1;
}

static uint8_t Byte(double at) {
  return (uint8_t)SDL_clamp((int)SDL_floor(at + 0.5), 0, 255);
}

/*
 * the ring round a shadow (a frame of its model, a square in the floor plane): in its frame's place, round its
 * corners' middle, from SHADOW_OUTLINE_INNER to SHADOW_OUTLINE_OUTER of the way to them; an inner vertex then an
 * outer each step round, and two polygons joining each pair to the next
 */
void ShadowOutlineRing(const svtx_frame *shadow, svtx_frame *ring, tgeo_polygon *polys) {
  double middle[3], reach, dx, dz, angle, radius;
  uint32_t i;
  int k, next;

  memcpy(ring, shadow, sizeof(svtx_frame));
  ring->length = SHADOW_OUTLINE_RING_VERTICES;
  middle[0] = middle[1] = middle[2] = 0;
  for (i=0;i<shadow->length;i++) {
    middle[0] += shadow->vertices[i].x;
    middle[1] += shadow->vertices[i].y;
    middle[2] += shadow->vertices[i].z;
  }
  for (k=0;k<3;k++)
    middle[k] /= shadow->length ? shadow->length : 1;
  for (reach=0, i=0;i<shadow->length;i++) {
    dx = shadow->vertices[i].x - middle[0];
    dz = shadow->vertices[i].z - middle[2];
    reach = SDL_max(reach, SDL_sqrt(dx*dx + dz*dz));
  }
  memset(ring->vertices, 0, SHADOW_OUTLINE_RING_VERTICES * sizeof(svtx_vertex));
  for (k=0;k<SHADOW_OUTLINE_RING_VERTICES;k++) {
    angle = 2 * 3.14159265358979323846 * (k / 2) / SHADOW_OUTLINE_SEGMENTS;
    radius = reach * (k % 2 ? SHADOW_OUTLINE_OUTER : SHADOW_OUTLINE_INNER) / 100;
    ring->vertices[k].x = Byte(middle[0] + radius * SDL_cos(angle));
    ring->vertices[k].y = Byte(middle[1]);
    ring->vertices[k].z = Byte(middle[2] + radius * SDL_sin(angle));
    ring->vertices[k].normal_y = 127;
  }
  for (k=0;k<SHADOW_OUTLINE_SEGMENTS;k++) {
    next = (2*k + 2) % SHADOW_OUTLINE_RING_VERTICES;
    Corners(&polys[2*k], 2*k, 2*k + 1, next);
    Corners(&polys[2*k + 1], 2*k + 1, next + 1, next);
  }
}

/* the ring's model: its polygons, at the shadow's scale, all one faint yellow added to the floor, seen from both
   sides */
void ShadowOutlineHeader(tgeo_header *header, int32_t scale) {
  memset(header, 0, sizeof(tgeo_header) + sizeof(tgeo_texinfo));
  header->poly_count = SHADOW_OUTLINE_RING_POLYS;
  header->scale_x = header->scale_y = header->scale_z = scale;
  header->texinfo_count = 1;
  header->texinfos[0].r = SHADOW_OUTLINE_R;
  header->texinfos[0].g = SHADOW_OUTLINE_G;
  header->texinfos[0].b = SHADOW_OUTLINE_B;
  header->texinfos[0].no_cull = 1;
  header->texinfos[0].semi_trans = SHADOW_OUTLINE_BLEND;
}
