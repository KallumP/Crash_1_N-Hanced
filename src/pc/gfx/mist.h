#ifndef _PC_GFX_MIST_H_
#define _PC_GFX_MIST_H_

#include "geom.h"

/* fog to a colour other than black. the game's own fades a polygon's colour but not its texture */
typedef struct {
  int32_t start_depth;
  int32_t complete_depth; /* 0 for no mist */
  rgb8 color;
} mist_range;

static inline int MistExists(const mist_range *mist) { return mist->complete_depth != 0; }

static inline mist_range MistFromFog(rgb8 color, int32_t start_depth, int32_t complete_depth) {
  mist_range mist = { 0 };

  if (!color.r && !color.g && !color.b) { return mist; }
  mist.start_depth = start_depth;
  mist.complete_depth = complete_depth;
  mist.color = color;
  return mist;
}

static inline float MistShareAt(const mist_range *mist, int32_t depth) {
  if (!MistExists(mist) || depth <= mist->start_depth) { return 0; }
  if (depth >= mist->complete_depth) { return 1; }
  return (float)(depth - mist->start_depth) / (mist->complete_depth - mist->start_depth);
}

/* past this share a thing thins out too, or it would show against a sky of another colour */
#define MIST_THINS_FROM 0.75f

static inline float MistSolidity(float share) {
  if (share <= MIST_THINS_FROM) { return 1; }
  return (1 - share) / (1 - MIST_THINS_FROM);
}

#endif /* _PC_GFX_MIST_H_ */
