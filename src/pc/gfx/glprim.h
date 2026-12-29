#ifndef _PC_GFX_GLPRIM_H_
#define _PC_GFX_GLPRIM_H_

#include <stdint.h>

/* a prim's flags: its blend mode in the low 2 bits, then the marks below */
#define GL_PRIM_BLEND_BITS  3
#define GL_PRIM_ALPHA_BLEND 0 /* by the prim's alpha; the ps1's half and half, as its alpha is full */
#define GL_PRIM_ADDITIVE    1
#define GL_PRIM_SUBTRACTIVE 2
#define GL_PRIM_SOLID       3

/* a 3d model triangle, for depth testing */
#define GL_PRIM_DEPTH 4

/*
 * a level (world) triangle that can write depth.
 * a custom level's sort lists can't order its polygons against the models
 * the way the original levels' hand-made ones do (e.g. a crate just behind
 * a pillar is drawn over it), so in custom levels the level writes depth
 * and models are depth tested against it. the level itself is still drawn
 * in sort list order
 */
#define GL_PRIM_LEVEL 8

/* a ghost's triangle: see through by its colours' alpha */
#define GL_PRIM_GHOST 16

/* a painted sky, which mist doesn't cover */
#define GL_PRIM_BACKDROP 32

/* a gem's additive triangle in mist, as tinted glass: light added over white doesn't show */
#define GL_PRIM_GLASS 64
#define GL_GLASS_ALPHA 0xC0000000u /* of 0xFFFFFFFF */

/*
 * a shadow a custom level's floor can be over (shadow_depth.h) is drawn twice: at that floor's depth where the
 * level's drawn, and at its own where a model is, so it's under a player's feet but on top of a crate
 */
#define GL_PRIM_SHADOW_ON_FLOOR  128
#define GL_PRIM_SHADOW_ON_MODELS 256

static inline int GLPrimBlendMode(int flags) { return flags & GL_PRIM_BLEND_BITS; }

static inline int GLPrimIsAddedOrSubtracted(int flags) {
  return GLPrimBlendMode(flags) == GL_PRIM_ADDITIVE || GLPrimBlendMode(flags) == GL_PRIM_SUBTRACTIVE;
}

static inline int GLModelPrimFlags(int blend_mode, int is_gem, int in_mist) {
  if (is_gem && in_mist && blend_mode == GL_PRIM_ADDITIVE)
    return GL_PRIM_ALPHA_BLEND | GL_PRIM_GLASS | GL_PRIM_DEPTH;
  return blend_mode | GL_PRIM_DEPTH;
}

static inline int GLPrimIsMisted(int flags) { return (flags & GL_PRIM_BACKDROP) == 0; }

/* a ghost's is in its colours */
static inline uint32_t GLPrimAlpha(int flags) {
  if (flags & GL_PRIM_GLASS) { return GL_GLASS_ALPHA; }
  return 0xFFFFFFFF;
}

#endif /* _PC_GFX_GLPRIM_H_ */
