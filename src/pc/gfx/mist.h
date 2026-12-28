#ifndef _PC_GFX_MIST_H_
#define _PC_GFX_MIST_H_

#include "geom.h"

/* fog to a colour other than black, whose own shader leaves textures showing (pc) */
typedef struct {
  int32_t start;    /* depth it starts at */
  int32_t complete; /* depth nothing shows from; 0 for no mist */
  rgb8 color;
} mist_range;

static inline int MistIsIn(const mist_range *mist) { return 0; }

static inline mist_range MistFromFog(int in_fog, rgb8 color, int32_t start, int32_t complete) {
  mist_range mist = { 0 };

  return mist;
}

/* how much of a thing's colour is the mist's, from 0 to 1 */
static inline float MistShareAt(const mist_range *mist, int32_t depth) { return 0; }

/* past this share a thing thins out too, or it would show against a sky of another colour */
#define MIST_THINS_FROM 0.75f

/* how solid a thing with that share of mist is, from 0 to 1 */
static inline float MistSolidity(float share) { return 0; }

#endif /* _PC_GFX_MIST_H_ */
