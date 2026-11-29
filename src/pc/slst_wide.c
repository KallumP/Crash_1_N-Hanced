/*
 * a custom level's wide sort list change. see slst_wide.h
 */
#include "slst_wide.h"

/* a side of a change: its runs, each a place, a count and that many ids */
typedef struct {
  const uint16_t *words;
  int runs;
} slst_runs;

typedef struct {
  int place, count;
  const uint16_t *ids;
} slst_run;

/* the run at words (up to end), and how many words it takes; 0 if it runs past end */
static int RunAt(const uint16_t *words, const uint16_t *end, slst_run *run) {
  if (words >= end) { return 0; }
  if (words[0] & SLST_WIDE_SINGLE) {
    run->place = words[0] & ~SLST_WIDE_SINGLE;
    run->count = 1;
    run->ids = &words[1];
  } else {
    if (words + 1 >= end) { return 0; }
    run->place = words[0];
    run->count = words[1];
    run->ids = &words[2];
  }
  return run->ids + run->count <= end ? (int)(run->ids + run->count - words) : 0;
}

/* the side starting at words[at] (up to length), and where the next starts; -1 if it runs past length */
static int Runs(const uint16_t *words, int length, int at, slst_runs *side) {
  slst_run run;
  int i, size;

  if (at >= length) { return -1; }
  side->runs = words[at++];
  side->words = &words[at];
  for (i=0;i<side->runs;i++) {
    if (!(size = RunAt(&words[at], &words[length], &run))) { return -1; }
    at += size;
  }
  return at;
}

/* src without the runs' ids, into dst; how many are left, or -1 */
static int Without(const slst_runs *side, const uint16_t *src, int src_length, uint16_t *dst, int most) {
  const uint16_t *at;
  slst_run run;
  int i, k, length;

  at = side->words;
  k = 0;
  if (side->runs) { at += RunAt(at, at + 0x10000, &run); }
  for (i=0, length=0;i<src_length;i++) {
    if (k < side->runs && i >= run.place && i < run.place + run.count) {
      if (i == run.place + run.count - 1 && ++k < side->runs) { at += RunAt(at, at + 0x10000, &run); }
      continue;
    }
    if (length == most) { return -1; }
    dst[length++] = src[i];
  }
  return k == side->runs ? length : -1;
}

/* the runs' ids put into dst at their places, going up; how many it then holds, or -1 */
static int With(const slst_runs *side, uint16_t *dst, int length, int most) {
  const uint16_t *at;
  slst_run run;
  int k, i;

  at = side->words;
  for (k=0;k<side->runs;k++) {
    at += RunAt(at, at + 0x10000, &run);
    if (length + run.count > most || run.place > length) { return -1; }
    for (i=length-1;i>=run.place;i--)
      dst[i + run.count] = dst[i];
    for (i=0;i<run.count;i++)
      dst[run.place + i] = run.ids[i];
    length += run.count;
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
