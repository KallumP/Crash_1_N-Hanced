#ifndef _PC_RIDE_H_
#define _PC_RIDE_H_

#include "common.h"
#include "formats/svtx.h"
#include "formats/tgeo.h"
#include "gool.h"
#include "ns.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * in co-op on the hog levels player two takes the hog's place, each player as his own model. as crash, player one's
 * riding crash, with the hog folded away, sits on player two's shoulders, and
 * player two runs beneath him with crash's own run.
 * positions are in a model's own units: (frame x - 128 + vertex x), and so on
 */
#define RIDE_MAX_VERTICES 1024
#define RIDE_FRAME_WORDS  ((sizeof(svtx_frame) + RIDE_MAX_VERTICES*sizeof(svtx_vertex) + 3) / 4)

#define RIDE_SEAT_Y       19  /* how far the rider sits above the hog's back: on the mount's shoulders */
#define RIDE_SEAT_Z       -30 /* and how far back: holding on to the mount's shoulders */

#define RIDE_MODEL_SEAT_Z -30 /* how far back crash sits on another model: the hitbox is centred on what carries him */

#define RIDE_HOG_HEAD_Z   10 /* its head is in front of this, its back behind */
#define RIDE_HOG_BACK_Y   122400 /* the hog's back above the floor, in world units: 51 of his model's, at its scale (9600) */

#define RIDE_RIDER_HEIGHT_Y 195600 /* the tallest a model rides, in world units: crash's height, standing */

#define RIDE_SEATED       0x1000 /* a seat share of all of the lift onto the shoulders */

extern int RideRiderFrame(const svtx_frame *ridden, const svtx_frame *first,
  const tgeo_polygon *polys, uint32_t poly_count, uint32_t seat_share, svtx_frame *rider);

extern int RideHogFrame(const svtx_frame *ridden, const svtx_frame *first,
  const tgeo_polygon *polys, uint32_t poly_count, svtx_frame *hog_alone);

/* where he is at the start of the level: the hog animation he's in */
#define RIDE_STANDING_BY  0 /* standing by the hog (WH5hV, WH6hV) */
#define RIDE_CLIMBING_ON  1 /* jumping on (WH7hV) */
#define RIDE_RIDING       2

extern void RideSeatRider(svtx_frame *rider, int32_t above_back, uint32_t seat_share);
extern uint32_t RideSeatShare(int stage, int frame_idx, int frame_count);
extern int32_t RideLiftY(int32_t mount_top, uint32_t seat_share);
/* how far crash is moved forward, in his model's units, to sit on another model */
int32_t RideModelSeatZ(uint32_t seat_share);
extern int32_t RideRiderScale(int32_t scale, int32_t height);
extern int RideTurn(const svtx_frame *from, uint32_t angle, svtx_frame *to);
extern int32_t RideHogBackY(const svtx_frame *ridden, const svtx_frame *first,
  const tgeo_polygon *polys, uint32_t poly_count);
extern int RideIsHogLevel(uint32_t lid);
extern int RideRunFrame(int hog_frame_idx, int hog_frame_count, int run_frame_count);

extern int RideDraw(entry *svtx, int frame_idx, void *ot, gool_object *obj);
extern void RideDrawMountAlone(entry *svtx, int frame_idx, void *ot, gool_object *obj);

#ifdef __cplusplus
}
#endif

#endif /* _PC_RIDE_H_ */
