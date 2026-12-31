#ifndef _GFX_H_
#define _GFX_H_

#include "common.h"
#include "geom.h"
#include "ns.h"
#include "gool.h"

#include "level.h"

#include "formats/gool.h"
#include "formats/svtx.h"
#include "pc/outfit.h"
#include "formats/cvtx.h"
#include "formats/tgeo.h"
#include "formats/zdat.h"

#ifdef __cplusplus
extern "C" {
#endif

/* the camera's position, rotation and scale, together, as the code reads
   them as a gool_vectors */
typedef struct {
  vec trans;
  ang rot;
  vec scale;
} cam_state;

extern cam_state cam;
extern cam_state cam_prev;

#define cam_trans cam.trans
#define cam_rot cam.rot
#define cam_scale cam.scale
#define cam_trans_prev cam_prev.trans
#define cam_rot_prev cam_prev.rot
#define cam_scale_prev cam_prev.scale

extern int TgeoOnLoad(entry *tgeo);

extern void GfxInitMatrices();
extern void GfxUpdateMatrices();
extern void GfxSetScreenProj(uint32_t proj);
extern uint32_t GfxGetScreenProj();
extern void GfxResetCam(vec *trans);
extern int GfxDrawsObjectAtDepth(gool_object *obj, int32_t z);
extern int GfxCalcObjectMatrices(svtx_frame *frame, tgeo_header *t_header,
  gool_object *obj, int flag, int32_t *zdist);
extern void GfxTransformSvtx(svtx_frame *frame, void *ot, gool_object *obj);
extern void GfxTransformCvtxInOutfit(cvtx_frame *frame, void *ot, gool_object *obj, const crash_outfit *outfit);
extern void GfxTransformSvtxInOutfit(svtx_frame *frame, void *ot, gool_object *obj,
  const crash_outfit *outfit);
extern void GfxTransformCvtx(cvtx_frame *frame, void *ot, gool_object *obj);
extern void GfxTransformFragment(
  gool_frag *frag, int32_t z, eid_t tpag, bound2 *bound, void *ot);
extern void GfxTransformFontChar(gool_object *obj,
  gool_glyph *glyph, int32_t z, eid_t tpag, bound2 *bound, void *ot,
  int gouraud);
extern void GfxTransformFontSlash(gool_object *obj, gool_glyph *like_glyph,
  int32_t z, bound2 *bound, void *ot, int gouraud);
extern void GfxTransform(vec *in, mat16 *mat, vec *out);
extern void GfxLoadWorlds(zone_header *header);
extern void GfxPlaceWorld(zone_world *world, wgeo_header *w_header);
extern void GfxTransformWorlds(void *ot);
extern void GfxTransformWorldsFog(void *ot);
extern void GfxMoveRipple(void);
extern void GfxSetMist(void);
extern void GfxTransformWorldsRipple(void *ot);
extern void GfxTransformWorldsLightning(void *ot);
extern void GfxTransformWorldsDark(void *ot);
extern void GfxTransformWorldsDark2(void *ot);
extern void GfxTransformCurZoneWorlds(void *ot);
extern void GfxAnimMapPaths(uint32_t flags_a, uint32_t flags_b);
extern int sub_8001A5F4(int type, uint8_t *icon, int idx, rect2 *rect);
extern void sub_8001A754(char *dst, int id, char *src, int len);

#ifdef __cplusplus
}
#endif

#endif /* _GFX_H_ */
