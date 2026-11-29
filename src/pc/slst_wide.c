/*
 * a custom level's wide sort list change. see slst_wide.h
 */
#include "slst_wide.h"

/* src without the ids at places (each a place and id pair), into dst; how many are left, or -1 */
static int Without(const uint16_t *pairs, int count, const uint16_t *src, int src_length, uint16_t *dst, int most) {
  int i, k, length;

  for (i=0, k=0, length=0;i<src_length;i++) {
    if (k < count && pairs[2*k] == i) { k++; continue; }
    if (length == most) { return -1; }
    dst[length++] = src[i];
  }
  return k == count ? length : -1;
}

/* the ids of pairs put into dst at their places, going up; how many it then holds, or -1 */
static int With(const uint16_t *pairs, int count, uint16_t *dst, int length, int most) {
  int k, i, place;

  for (k=0;k<count;k++) {
    place = pairs[2*k];
    if (length == most || place > length) { return -1; }
    for (i=length;i>place;i--)
      dst[i] = dst[i-1];
    dst[place] = pairs[2*k + 1];
    length++;
  }
  return length;
}

/* src (src_length ids) changed by words (length of them), into dst (room for most): forward, to the list after; or
   back, to the list before. how many ids dst holds; -1 for a change that doesn't fit */
int SlstWideApply(const uint16_t *words, int length, const uint16_t *src, int src_length, uint16_t *dst,
  int most, int dir) {
  const uint16_t *removes, *adds, *taken, *put;
  int remove_count, add_count, taken_count, put_count, kept;

  if (length < 1) { return -1; }
  remove_count = words[0];
  if (length < 2 + 2*remove_count) { return -1; }
  removes = &words[1];
  add_count = words[1 + 2*remove_count];
  adds = &words[2 + 2*remove_count];
  if (length < 2 + 2*remove_count + 2*add_count) { return -1; }
  taken = dir == SLST_WIDE_FORWARD ? removes : adds;
  taken_count = dir == SLST_WIDE_FORWARD ? remove_count : add_count;
  put = dir == SLST_WIDE_FORWARD ? adds : removes;
  put_count = dir == SLST_WIDE_FORWARD ? add_count : remove_count;
  kept = Without(taken, taken_count, src, src_length, dst, most);
  if (kept < 0) { return -1; }
  return With(put, put_count, dst, kept, most);
}
