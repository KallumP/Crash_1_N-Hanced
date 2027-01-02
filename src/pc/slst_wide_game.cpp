/*
 * a custom level's wide sort list changes, applied as the camera moves (pc). see slst_wide.h
 */
#include <stdio.h>
#include "slst_wide.h"
#include "slst.h"

extern lid_t cur_lid;

/* a change that doesn't apply leaves the list as it is: a broken level is drawn from a stale list, not past its end */
void SlstWideUpdate(slst_item *item, poly_id_list *src, poly_id_list *dst, int dir) {
  static int told = 0;
  int length;

  length = SlstWideApply(reinterpret_cast<uint16_t*>(item->poly_ids), item->length,
    reinterpret_cast<uint16_t*>(src->ids), src->len, reinterpret_cast<uint16_t*>(dst->ids),
    SlstPolyIdCount(cur_lid), dir);
  if (length < 0) {
    if (!told) { fprintf(stderr, "a sort list change in this level doesn't apply: some of it may not be drawn\n"); }
    told = 1;
    memcpy(dst, src, sizeof(poly_id_list) + src->len*sizeof(poly_id));
    return;
  }
  dst->len = length;
  dst->type = src->type;
}
