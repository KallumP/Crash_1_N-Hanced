#ifndef _SOFT_H_
#define _SOFT_H_

#include "common.h"
#include "geom.h"
#include "gool.h"
#include "formats/svtx.h"
#include "formats/cvtx.h"
#include "formats/tgeo.h"
#include "formats/wgeo.h"
#include "formats/slst.h"
#include "formats/zdat.h"
#include "pc/gfx/magnitude.h"
#include "pc/gfx/mist.h"
#include "pc/outfit.h"

#ifdef __cplusplus
extern "C" {
#endif

/* this structure is a combination of values
   some are the equivalent of GTE state/register values used in the original
   the rest are the equivalent of shader parameters passed in scratch memory in
   the original

   it does not include poly ids, ordering table, or pointer to tail of primitive memory */
typedef struct {
  zone_world worlds[8];
  vec2 screen;
  uint32_t screen_proj;
  vec trans;
  mat16 m_rot;
  mat16 m_light;
  mat16 m_color;
  rgb8 far_color;
  rgb8 back_color;
  int32_t far_t1;
  int32_t far_t2;
  rgb8 far_color1;
  rgb8 far_color2;
  int32_t tri_wave[16];
  vec illum;
  uint32_t shamt_add;
  uint32_t shamt_sub;
  uint32_t amb_fx0;
  uint32_t amb_fx1;
  const crash_outfit *outfit; /* 0 to draw the model as it is */
  int every_polygon; /* of the worlds, not a sort list's (everypoly.h) */
  int32_t near_clip; /* how near the camera every polygon is cut off (nearclip.h) */
  int32_t depth_max; /* no polygon wholly deeper is drawn, with every one drawn */
  int seen_from_a_players_eyes; /* polygons are drawn from behind too (worldcull.h) */
  mist_range zone_mist;
  int cvtx_is_gem;
  int is_sunk_shadow; /* the model is a shadow a custom level's floor can be over (shadow_depth.h) */
  int32_t camera_height; /* over that shadow */
  int picture_columns; /* how wide the picture is (screen_fit.h) */
  /* which of a model's polygons SwTransformSvtx draws; 0 for all of them */
  int (*draws_polygon)(const svtx_frame *frame, const tgeo_polygon *polygon);
} sw_transform_struct;

static inline int SwDrawsEveryPolygon(const sw_transform_struct *params) {
  return params->every_polygon;
}

static inline void SwDrawEveryPolygon(sw_transform_struct *params, int32_t near_clip) {
  params->every_polygon = 1;
  params->near_clip = near_clip;
  params->depth_max = INT32_MAX;
}

/* after SwDrawEveryPolygon, until SwDrawSortLists */
static inline void SwDrawAsSeenFromAPlayersEyes(sw_transform_struct *params) {
  params->seen_from_a_players_eyes = 1;
}

static inline void SwDrawSortLists(sw_transform_struct *params) {
  params->every_polygon = 0;
  params->near_clip = 0;
  params->seen_from_a_players_eyes = 0;
}

extern int SwRot(vec *in, vec *out, mat16 *m_rot);
extern int SwRotTrans(vec *in, vec *out, vec *trans, mat16 *m_rot);
extern int SwRotTransPers(vec *in, vec *out, vec *trans, mat16 *m_rot,
  vec2 *offs, uint32_t proj);
extern void SwTransposeMatrix(mat16 *m);
extern void SwMulMatrix(mat16 *m_l, mat16 *m_r);
extern void SwRotMatrixYXY(mat16 *m_rot, ang *rot);
extern void SwRotMatrixZXY(mat16 *m_rot, ang *rot);
extern void SwScaleMatrix(mat16 *m_scale, vec *v);
extern void SwCalcObjectMatrices(mat16 *m_rot, tgeo_header *header,
  gool_vectors *vectors, gool_colors *colors, sw_transform_struct *params);
extern void SwCalcObjectRotMatrix(mat16 *m_rot, tgeo_header *header,
  gool_vectors *vectors, sw_transform_struct *params);
extern int SwCalcSpriteRotMatrix(gool_vectors *obj_vectors,
  gool_vectors *cam_vectors, int flag, int shrink, mat16 *m_rot,
  int32_t depth, int32_t max_depth, sw_transform_struct *params);
extern void SwTransformSvtx(svtx_frame *frame, void *ot,
  tgeo_polygon *polys, tgeo_header *header, int32_t cull_face,
  uint32_t far, void **prims_tail, rect28 *regions, int flag,
  sw_transform_struct *params);
extern void SwTransformCvtx(cvtx_frame *frame, void *ot,
  tgeo_polygon *polys, tgeo_header *header, int32_t cull_face,
  uint32_t far, void **prims_tail, rect28 *regions, int shamt,
  sw_transform_struct *params);
extern void SwTransformSprite(void *ot, texinfo2 *info, eid_t tpag,
  int size, uint32_t far, void **prims_tail, const rect28 *regions,
  sw_transform_struct *params);
extern void SwTransformHalo(void *ot, int size, rgb8 color, uint32_t far,
  void **prims_tail, sw_transform_struct *params);
extern void SwProjectBound(bound *lbound, vec *col,
  vec *trans, vec *_cam_trans, bound2 *extents);
extern void SwTransformWorlds(poly_id_list *poly_id_list, void *ot,
  int32_t proj, int anim_phase, void **prims_tail, sw_transform_struct *params);
extern void SwTransformWorldsFog(poly_id_list *poly_id_list, void *ot,
  int32_t proj, int anim_phase, void **prims_tail, sw_transform_struct *params);
extern void SwTransformWorldsRipple(poly_id_list *poly_id_list, void *ot,
  int32_t proj, int anim_phase, void **prims_tail, sw_transform_struct *params);
extern void SwTransformWorldsLightning(poly_id_list *poly_id_list, void *ot,
  int32_t proj, int anim_phase, void **prims_tail, sw_transform_struct *params);
extern void SwTransformWorldsDark(poly_id_list *poly_id_list, void *ot,
  int32_t proj, int anim_phase, void **prims_tail, sw_transform_struct *params);
extern void SwTransformWorldsDark2(poly_id_list *poly_id_list, void *ot,
  int32_t proj, int anim_phase, void **prims_tail, sw_transform_struct *params);

#ifdef __cplusplus
}
#endif

#endif /* _SOFT_H_ */
