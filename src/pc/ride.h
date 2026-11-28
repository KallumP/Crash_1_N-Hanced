#ifndef _PC_RIDE_H_
#define _PC_RIDE_H_

#include "common.h"
#include "formats/svtx.h"
#include "formats/tgeo.h"
#include "gool.h"
#include "ns.h"

/*
 * in co-op on the hog levels player two takes the hog's place: player one's
 * riding crash, with the hog folded away, sits on player two's shoulders, and
 * player two is crash's standing model posed into a run beneath him.
 * positions are in a model's own units: (frame x - 128 + vertex x), and so on
 */
#define RIDE_MAX_VERTICES 1024
#define RIDE_FRAME_WORDS  ((sizeof(svtx_frame) + RIDE_MAX_VERTICES*sizeof(svtx_vertex) + 3) / 4)

#define RIDE_SEAT_Y       24  /* how far the rider sits above the hog's back: on the mount's shoulders */
#define RIDE_SEAT_Z       -10 /* and how far back: behind the mount's head */

/* crash's standing model (WW10V's first frame) */
#define RIDE_HIP_Y        29  /* where his legs meet his shorts */
#define RIDE_SHOULDER_Y   60
#define RIDE_ARM_TOP_Y    63  /* his ears are above this */
#define RIDE_MIDDLE_X     -3  /* between his left and right */
#define RIDE_ARM_X        11  /* how far out from his middle his arms are */

#define RIDE_STRIDE       0x18E /* how far a leg or arm swings each way: 35 degrees */
#define RIDE_LEAN         0x089 /* how far forward he leans into his run: 12 degrees */

extern int RideRiderFrame(const svtx_frame *ridden, const svtx_frame *first,
  const tgeo_polygon *polys, uint32_t poly_count, svtx_frame *rider);
extern int RideMountFrame(const svtx_frame *standing, uint32_t phase, svtx_frame *mount);

extern entry *RideFindEntry(uint8_t *pages, size_t size, eid_t eid);
extern int RideRunFrame(int hog_frame_idx, int hog_frame_count, int run_frame_count);

extern int RideDraw(entry *svtx, int frame_idx, void *ot, gool_object *obj);

#endif /* _PC_RIDE_H_ */
