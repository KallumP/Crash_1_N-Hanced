#ifndef _SLST_H_
#define _SLST_H_

#include "common.h"
#include "formats/slst.h"

#ifdef __cplusplus
extern "C" {
#endif

extern poly_id_list *poly_id_buf1;
extern poly_id_list *poly_id_buf2;
extern poly_id_list *next_poly_ids;

#define cur_poly_ids poly_id_buf1
#define prev_poly_ids poly_id_buf2

/* custom levels (pc) list more polygons than the game's own, so they draw
   further, changed by wide changes (pc/slst_wide.h). two bytes an id, so a
   path's first and last full lists about fill a page */
#define SLST_CUSTOM_POLY_IDS 16383

/* how many polygons a level's sort lists hold */
static inline int SlstPolyIdCount(lid_t lid) {
  if (lid == LID_TITLE || lid == LID_INTRO)
    return 2610;
  if (lid == LID_TEST) /* not in orig */
    return SLST_CUSTOM_POLY_IDS;
  return 1460;
}

extern int SlstInit();
extern int SlstKill();
extern poly_id_list *SlstUpdate(slst_item *item,
  poly_id_list *src, poly_id_list *dst, int dir);

#ifdef __cplusplus
}
#endif

#endif /* _SLST_H_ */
