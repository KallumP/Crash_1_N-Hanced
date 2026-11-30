#ifndef _PC_STANDIN_FRAME_H_
#define _PC_STANDIN_FRAME_H_

#include <SDL2/SDL.h>
#include "formats/tgeo.h"
#include "formats/svtx.h"

/* a polygon's corner's vertex, by its number in the frame */
static inline int StandInCorner(const tgeo_polygon *poly, int corner) {
  uint16_t offsets[3];

  offsets[0] = poly->a_idx; offsets[1] = poly->b_idx; offsets[2] = poly->c_idx;
  return offsets[corner] / sizeof(svtx_vertex);
}

/* where a frame's vertex is, in its model's units: (frame - 128 + vertex) on each axis */
static inline void StandInAbsolute(const svtx_frame *frame, int idx, int32_t at[3]) {
  at[0] = frame->x - 128 + frame->vertices[idx].x;
  at[1] = frame->y - 128 + frame->vertices[idx].y;
  at[2] = frame->z - 128 + frame->vertices[idx].z;
}

/* a frame's vertex put at at (StandInAbsolute's units), its normal from normal */
static inline void StandInPlaceAt(svtx_frame *frame, int idx, const int32_t at[3], const svtx_vertex *normal) {
  frame->vertices[idx] = *normal;
  frame->vertices[idx].x = SDL_clamp(at[0] - (frame->x - 128), 0, 255);
  frame->vertices[idx].y = SDL_clamp(at[1] - (frame->y - 128), 0, 255);
  frame->vertices[idx].z = SDL_clamp(at[2] - (frame->z - 128), 0, 255);
}

#endif /* _PC_STANDIN_FRAME_H_ */
