#ifndef _PC_GFX_MIST_H_
#define _PC_GFX_MIST_H_

#include "geom.h"
#include "formats/zdat.h"

/* fog to a colour other than black. the game's own fades a polygon's colour but not its texture */
typedef struct {
  int32_t start_depth;
  int32_t complete_depth; /* 0 for no mist */
  rgb8 color;
} mist_range;

static inline int MistExists(const mist_range *mist) { return mist->complete_depth != 0; }

/* lightning and the dark have shaders of their own, which come before fog's */
static inline int MistZoneIsFoggy(uint32_t zone_flags) {
  return (zone_flags & ZONE_FLAG_FOG) && !(zone_flags & (ZONE_FLAG_DARK2 | ZONE_FLAG_LIGHTNING));
}

#define MIST_FOG_DEPTH 4096 /* the game's fog is 12 bit fixed point, a step for each unit of depth */

/* each nearness halves how deep the fog is */
static inline mist_range MistFromFog(rgb8 color, int32_t start_depth, int nearness) {
  mist_range mist = { 0 };

  if (!color.r && !color.g && !color.b) { return mist; }
  mist.start_depth = start_depth;
  mist.complete_depth = start_depth + (MIST_FOG_DEPTH >> nearness);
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

/* a thinned out vertex writes its depth in full, or a model's far side would show through its near one */
static inline uint32_t MistAlpha(uint32_t alpha, float share, int only_writes_depth) {
  if (only_writes_depth) { return alpha; }
  return (uint32_t)((double)alpha * MistSolidity(share));
}

#endif /* _PC_GFX_MIST_H_ */
