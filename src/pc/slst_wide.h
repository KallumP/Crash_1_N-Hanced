#ifndef _PC_SLST_WIDE_H_
#define _PC_SLST_WIDE_H_

#include "common.h"
#include "formats/slst.h"

/*
 * a custom level's sort list change (pc), wide enough for lists past 4095 polygons: the game's own changes give
 * places in 12 bits. its words: how many runs of ids it removes, then each run's place in the list before, its count
 * and its ids (or, for one id, its place flagged SLST_WIDE_SINGLE and the id); then how many runs it adds, then each
 * one's place in the list after, laid out the same. places run upwards. the removed ids are kept, so it can be undone, as the camera goes back
 */
#define SLST_WIDE_CHANGE  3 /* its item type: odd, as a change is */
#define SLST_WIDE_SINGLE  0x8000 /* a run's place flagged with this is a run of one id, without a count */
#define SLST_WIDE_FORWARD 1
#define SLST_WIDE_BACK    0

extern int SlstWideApply(const uint16_t *words, int length, const uint16_t *src, int src_length, uint16_t *dst,
  int most, int dir);
extern void SlstWideUpdate(slst_item *item, poly_id_list *src, poly_id_list *dst, int dir);

#endif /* _PC_SLST_WIDE_H_ */
