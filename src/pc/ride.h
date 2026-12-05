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
 * player two runs beneath him with crash's own run.
 * positions are in a model's own units: (frame x - 128 + vertex x), and so on
 */
#define RIDE_MAX_VERTICES 1024
#define RIDE_FRAME_WORDS  ((sizeof(svtx_frame) + RIDE_MAX_VERTICES*sizeof(svtx_vertex) + 3) / 4)

#define RIDE_SEAT_Y       19  /* how far the rider sits above the hog's back: on the mount's shoulders */
#define RIDE_SEAT_Z       -30 /* and how far back: holding on to the mount's shoulders */

#define RIDE_SEATED       0x1000 /* a seat share of all of the lift onto the shoulders */

/* up onto the mount's shoulders, by seat_share of the way */
extern void RideLift(uint32_t seat_share, int32_t *y, int32_t *z);
extern int RideRiderFrame(const svtx_frame *ridden, const svtx_frame *first,
  const tgeo_polygon *polys, uint32_t poly_count, uint32_t seat_share, svtx_frame *rider);
extern int RideHogFrame(const svtx_frame *ridden, const svtx_frame *first,
  const tgeo_polygon *polys, uint32_t poly_count, svtx_frame *hog);
extern int RideSeat(const svtx_frame *ridden, const svtx_frame *first,
  const tgeo_polygon *polys, uint32_t poly_count, uint32_t seat_share, int32_t seat[3]);

/* where he is at the start of the level: the hog animation he's in */
#define RIDE_STANDING_BY  0 /* standing by the hog (WH5hV, WH6hV) */
#define RIDE_CLIMBING_ON  1 /* jumping on (WH7hV) */
#define RIDE_RIDING       2

extern uint32_t RideSeatShare(int stage, int frame_idx, int frame_count);
extern int RideTurn(const svtx_frame *from, uint32_t angle, svtx_frame *to);
extern int RideRunFrame(int hog_frame_idx, int hog_frame_count, int run_frame_count);

extern int RideDraw(entry *svtx, int frame_idx, void *ot, gool_object *obj);

#endif /* _PC_RIDE_H_ */
