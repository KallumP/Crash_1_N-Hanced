#ifndef _PC_GFX_GLPRIM_H_
#define _PC_GFX_GLPRIM_H_

/* a prim's flags: its blend mode in the low 2 bits, then the marks below */
#define GL_PRIM_BLEND_BITS  3
#define GL_PRIM_ALPHA_BLEND 0 /* by the prim's alpha; the ps1's half and half, as its alpha is full */
#define GL_PRIM_ADDITIVE    1
#define GL_PRIM_SUBTRACTIVE 2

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

/* a backdrop's triangle: a painted sky, which mist doesn't cover */
#define GL_PRIM_BACKDROP 32

static inline int GLPrimBlendMode(int flags) { return flags & GL_PRIM_BLEND_BITS; }

static inline int GLPrimIsAddedOrSubtracted(int flags) {
  return GLPrimBlendMode(flags) == GL_PRIM_ADDITIVE || GLPrimBlendMode(flags) == GL_PRIM_SUBTRACTIVE;
}

#endif /* _PC_GFX_GLPRIM_H_ */
