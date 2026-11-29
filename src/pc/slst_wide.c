/*
 * a custom level's wide sort list change. see slst_wide.h
 */
#include "slst_wide.h"

/* a side of a change: its runs, each a place, a count and that many ids */
typedef struct {
  const uint16_t *words;
  int runs;
} slst_runs;

/* the side starting at words[at] (up to length), and where the next starts; -1 if it runs past length */
static int Runs(const uint16_t *words, int length, int at, slst_runs *side) {
  int i;

  if (at >= length) { return -1; }
  side->runs = words[at++];
  side->words = &words[at];
  for (i=0;i<side->runs;i++) {
    if (at + 2 > length) { return -1; }
    at += 2 + words[at + 1];
    if (at > length) { return -1; }
  }
  return at;
}

/* src without the runs' ids, into dst; how many are left, or -1 */
static int Without(const slst_runs *side, const uint16_t *src, int src_length, uint16_t *dst, int most) {
  const uint16_t *run;
  int i, k, length, start, end;

  run = side->words;
  for (i=0, k=0, length=0;i<src_length;i++) {
    start = k < side->runs ? run[0] : src_length;
    end = start + (k < side->runs ? run[1] : 0);
    if (i >= start && i < end) {
      if (i == end - 1) { run += 2 + run[1]; k++; }
      continue;
    }
    if (length == most) { return -1; }
    dst[length++] = src[i];
  }
  return k == side->runs ? length : -1;
}

/* the runs' ids put into dst at their places, going up; how many it then holds, or -1 */
static int With(const slst_runs *side, uint16_t *dst, int length, int most) {
  const uint16_t *run;
  int k, i, place, count;

  run = side->words;
  for (k=0;k<side->runs;k++, run += 2 + count) {
    place = run[0];
    count = run[1];
    if (length + count > most || place > length) { return -1; }
    for (i=length-1;i>=place;i--)
      dst[i + count] = dst[i];
    for (i=0;i<count;i++)
      dst[place + i] = run[2 + i];
    length += count;
  }
  return length;
}

/* src (src_length ids) changed by words (length of them), into dst (room for most): forward, to the list after; or
   back, to the list before. how many ids dst holds; -1 for a change that doesn't fit */
int SlstWideApply(const uint16_t *words, int length, const uint16_t *src, int src_length, uint16_t *dst,
  int most, int dir) {
  slst_runs removes, adds;
  int at, kept;

  at = Runs(words, length, 0, &removes);
  if (at < 0 || Runs(words, length, at, &adds) < 0) { return -1; }
  kept = Without(dir == SLST_WIDE_FORWARD ? &removes : &adds, src, src_length, dst, most);
  if (kept < 0) { return -1; }
  return With(dir == SLST_WIDE_FORWARD ? &adds : &removes, dst, kept, most);
}
