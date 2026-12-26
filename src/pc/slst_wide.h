#ifndef _PC_SLST_WIDE_H_
#define _PC_SLST_WIDE_H_

#include "common.h"
#include "formats/slst.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * a custom level's sort list change (pc): the game's own give places in 12 bits, short of a list of 16383. its words:
 *
 *   removes, then adds, each:  run count, then the runs
 *   a run:                     place, count, ids...  (one id: place | SLST_WIDE_SINGLE, id)
 *
 * removed runs' places are in the list before, added runs' in the list after, each side's going up. the removed ids
 * are kept, so the change can be undone as the camera goes back
 */
#define SLST_WIDE_CHANGE  3      /* its slst item type */
#define SLST_WIDE_SINGLE  0x8000 /* a place's flag for a run of one id, without a count; places stay under it */
#define SLST_WIDE_FORWARD 1      /* as SlstUpdate's dir */
#define SLST_WIDE_BACK    0

/* src changed into dst (room for most ids): forward to the list after, back to the one before; dst's length, or -1 */
extern int SlstWideApply(const uint16_t *words, int length, const uint16_t *src, int src_length, uint16_t *dst,
  int most, int dir);
extern void SlstWideUpdate(slst_item *item, poly_id_list *src, poly_id_list *dst, int dir);

#ifdef __cplusplus
}
#endif

#endif /* _PC_SLST_WIDE_H_ */
