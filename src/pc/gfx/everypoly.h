#ifndef _PC_GFX_EVERYPOLY_H_
#define _PC_GFX_EVERYPOLY_H_

#include "formats/slst.h"

/*
 * every polygon of a zone's worlds (pc). a sort list has only the polygons
 * the game's own camera sees from where it is on its path: seen from a
 * player's look (firstperson.h), looking another way, the rest are missing,
 * so all of them are drawn instead, hidden by depth and not by their order
 */
#define EVERY_POLYGON_WORLDS_MAX 8
/* a poly_id's poly_idx is 12 bits */
#define EVERY_POLYGON_IDS_MAX (EVERY_POLYGON_WORLDS_MAX * 4096)

/* the ids of each world's polygons into ids (room for EVERY_POLYGON_IDS_MAX); returns how many */
static inline int EveryPolygonIds(
  const uint32_t *poly_counts,
  int world_count,
  poly_id *ids) {
  uint32_t poly_idx;
  int world_idx, count;

  count = 0;
  for (world_idx=0;world_idx<world_count;world_idx++) {
    for (poly_idx=0;poly_idx<poly_counts[world_idx];poly_idx++) {
      ids[count].flag = 0;
      ids[count].world_idx = world_idx;
      ids[count].poly_idx = poly_idx;
      count++;
    }
  }
  return count;
}

#define OT_BACK  0 /* with every polygon drawn, only a backdrop's */
#define OT_FRONT 0x7FF

static inline int OtIndexAtDepth(int32_t far, int32_t corner_depths_sum, int back) {
  int z_idx;

  z_idx = far - corner_depths_sum/32;
  return limit(z_idx, back, OT_FRONT);
}

static inline int EveryPolygonOtIndex(int32_t far, int32_t corner_depths_sum) {
  return OtIndexAtDepth(far, corner_depths_sum, OT_BACK + 1);
}

#endif /* _PC_GFX_EVERYPOLY_H_ */
