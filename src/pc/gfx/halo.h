#ifndef _PC_GFX_HALO_H_
#define _PC_GFX_HALO_H_

#include "geom.h"

/*
 * a soft round glow on the screen (pc): a fan of triangles from its middle,
 * in the halo's colour, to a black rim. drawn added over what's behind it,
 * black adds nothing, so it fades out to its rim
 */
#define HALO_TRIANGLES 12

typedef struct {
  vec verts[3]; /* the middle, then two corners on the rim */
  rgb8 colors[3];
} halo_triangle;

#define HALO_RIM_RADIUS 4096

/* the way from the middle to each of the rim's corners, round a circle of that radius */
static const int16_t HALO_RIM[HALO_TRIANGLES][2] = {
  {  4096,     0 }, {  3547,  2048 }, {  2048,  3547 },
  {     0,  4096 }, { -2048,  3547 }, { -3547,  2048 },
  { -4096,     0 }, { -3547, -2048 }, { -2048, -3547 },
  {     0, -4096 }, {  2048, -3547 }, {  3547, -2048 },
};

/* the rim's corner that triangle idx starts at, and the one before ends at */
static inline vec HaloRimCorner(const vec *middle, int32_t radius, int idx) {
  const int16_t *way;
  vec corner;

  way = HALO_RIM[idx % HALO_TRIANGLES];
  corner.x = middle->x + (way[0] * radius) / HALO_RIM_RADIUS;
  corner.y = middle->y + (way[1] * radius) / HALO_RIM_RADIUS;
  corner.z = middle->z;
  return corner;
}

static inline void HaloTriangles(
  const vec *middle,
  int32_t radius,
  rgb8 color,
  halo_triangle *triangles) {
  const rgb8 black = { 0 };
  halo_triangle *triangle;
  int i;

  for (i=0;i<HALO_TRIANGLES;i++) {
    triangle = &triangles[i];
    triangle->verts[0] = *middle;
    triangle->verts[1] = HaloRimCorner(middle, radius, i);
    triangle->verts[2] = HaloRimCorner(middle, radius, i + 1);
    triangle->colors[0] = color;
    triangle->colors[1] = black;
    triangle->colors[2] = black;
  }
}

#define HALO_PULSE_FRAMES    60 /* game frames from dimmest to full and back: 2 seconds */
#define HALO_DIMMEST_PERCENT 50 /* of its colour */

/* how much of its colour a halo has frame game frames on: up from its dimmest to all of it, and back down */
static inline uint32_t HaloPulsePercent(uint32_t frame) {
  uint32_t into_pulse, from_dimmest;

  into_pulse = frame % HALO_PULSE_FRAMES;
  from_dimmest = into_pulse;
  if (into_pulse > HALO_PULSE_FRAMES / 2) {
    from_dimmest = HALO_PULSE_FRAMES - into_pulse;
  }
  return HALO_DIMMEST_PERCENT
    + (100 - HALO_DIMMEST_PERCENT) * from_dimmest / (HALO_PULSE_FRAMES / 2);
}

static inline rgb8 HaloScaledColor(rgb8 color, uint32_t percent) {
  rgb8 scaled = { 1, 2, 3 };
  return scaled;
}

static inline rgb8 HaloPulsedColor(rgb8 color, uint32_t frame) {
  uint32_t percent;
  rgb8 pulsed;

  percent = HaloPulsePercent(frame);
  pulsed.r = color.r * percent / 100;
  pulsed.g = color.g * percent / 100;
  pulsed.b = color.b * percent / 100;
  return pulsed;
}

#endif /* _PC_GFX_HALO_H_ */
