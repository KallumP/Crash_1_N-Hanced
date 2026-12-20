#ifndef _PC_GFX_GLDEPTH_H_
#define _PC_GFX_GLDEPTH_H_

#include <stdint.h>

/*
 * depth of 3d model triangles for the gl depth buffer (pc).
 *
 * vertex depths are the rotated z values used for the ot (gte sz units).
 * gl depth is 1 - near/z, which is linear in screen space, so it can be
 * interpolated across a triangle without perspective correction.
 */
#define GL_DEPTH_NEAR      64 /* vertex depths at or before this map to 0 */
#define GL_DEPTH_TOLERANCE 32 /* how far behind a model another can be and still draw over it */

static inline float GLDepthFromZ(int32_t z) {
  if (z <= GL_DEPTH_NEAR) { return 0.0f; }
  return 1.0f - ((float)GL_DEPTH_NEAR/(float)z);
}

/* prim flags bit marking a 3d model triangle for depth testing; the low 2 bits are the blend mode */
#define GL_PRIM_DEPTH 4

static inline int GLPrimDepthTested(int flags) { return (flags & GL_PRIM_DEPTH) != 0; }
static inline int GLPrimBlendMode(int flags) { return flags & 3; }

/* marked tris write depth unless they are additive (1) or subtractive (2) effects */
static inline int GLPrimWritesDepth(int flags) {
  return GLPrimDepthTested(flags) && GLPrimBlendMode(flags) != 1 && GLPrimBlendMode(flags) != 2;
}

/*
 * prim flags bit marking a level (world) triangle that can write depth.
 * a custom level's sort lists can't order its polygons against the models
 * the way the original levels' hand-made ones do (e.g. a crate just behind
 * a pillar is drawn over it), so in custom levels the level writes depth
 * and models are depth tested against it. the level itself is still drawn
 * in sort list order
 */
#define GL_PRIM_LEVEL 8

/* prim flags bit marking a ghost's tri (ghost.h): see through by its colours' alpha */
#define GL_PRIM_GHOST 16

/* a marked level tri, unless it's an additive (1) or subtractive (2) effect */
static inline int GLPrimLevelCanWriteDepth(int flags) {
  return (flags & GL_PRIM_LEVEL) != 0
    && GLPrimBlendMode(flags) != 1 && GLPrimBlendMode(flags) != 2;
}

static inline int GLPrimLevelWritesDepth(int flags, int level_has_depth) {
  return level_has_depth && GLPrimLevelCanWriteDepth(flags);
}

/*
 * with every polygon of a level drawn (everypoly.h), through a player's look
 * (firstperson.h) or in widescreen (widescreen.h), any level is as a custom
 * one: its sort lists are made for the game's camera and a 4:3 picture. its
 * own triangles are depth tested against each other too, as there's no list
 * to order them
 */
static inline int GLLevelHasDepth(int custom_level, int every_polygon) {
  return custom_level || every_polygon;
}

static inline int GLPrimLevelDepthTested(int flags, int every_polygon) {
  return every_polygon && (flags & GL_PRIM_LEVEL) != 0;
}

/*
 * every polygon of the level is too many to write each one's depth after it
 * as a model's is (GLWriteTriDepths):
 * a level triangle's is written as it's drawn, GL_DEPTH_TOLERANCE behind where
 * it is, so the level is that far back as a whole and a model just behind it
 * still draws over it
 */
static inline int GLPrimLevelWritesDepthAsDrawn(int flags, int every_polygon) {
  return GLPrimLevelDepthTested(flags, every_polygon) && GLPrimLevelCanWriteDepth(flags);
}

/*
 * with every polygon drawn the level's triangles are drawn by how far each is,
 * and a big one reaching behind a model can come after it: so models write
 * their depth there as they do with fix_model_draw_order, or it'd draw over them
 */
static inline int GLModelsHaveDepth(int fix_model_draw_order, int every_polygon) {
  return fix_model_draw_order || every_polygon;
}

/* against each other where models have depth, and against the level where it has */
static inline int GLPrimModelDepthTested(
  int flags,
  int models_have_depth,
  int level_has_depth) {
  return GLPrimDepthTested(flags) && (models_have_depth || level_has_depth);
}

/*
 * whether a level tri's corner depths can go in the depth buffer: not when
 * a corner is at or under half the projection distance, as the gte then
 * pushes it to the side of the screen (see gte.h) and depths across the
 * tri would be wrong
 */
static inline int GLLevelTriHasDepth(int32_t z0, int32_t z1, int32_t z2, int32_t proj) {
  return z0*2 > proj && z1*2 > proj && z2*2 > proj;
}

/* a depth tested tri reads every depth queued before it, a model's own tris among them, so they hide each other */
static inline int GLWritesQueuedDepthsBefore(int depth_tested, int queued) {
  return depth_tested && queued > 0;
}

#endif /* _PC_GFX_GLDEPTH_H_ */
