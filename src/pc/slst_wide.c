#include "slst_wide.h"

typedef struct {
  const uint16_t *words, *end;
  int run_count;
} slst_side;

typedef struct {
  int place, count;
  const uint16_t *ids;
} slst_run;

/* how many words the run at words takes; 0 if it runs past end */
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
  if (run->ids + run->count > end) { return 0; }
  return (int)(run->ids + run->count - words);
}

/* where the side after the one at words[at] starts; -1 if it runs past length */
static int ReadSide(const uint16_t *words, int length, int at, slst_side *side) {
  slst_run run;
  int i, size;

  if (at >= length) { return -1; }
  side->run_count = words[at++];
  side->words = &words[at];
  side->end = &words[length];
  for (i=0;i<side->run_count;i++) {
    if (!(size = RunAt(&words[at], side->end, &run))) { return -1; }
    at += size;
  }
  side->end = &words[at];
  return at;
}

/* src[from] up to src[to] put on the end of dst; its length then, or -1 past most */
static int Keep(const uint16_t *src, int from, int to, uint16_t *dst, int length, int most) {
  if (length + (to - from) > most) { return -1; }
  memcpy(&dst[length], &src[from], (to - from)*sizeof(uint16_t));
  return length + (to - from);
}

/* src without the side's runs, into dst; its length, or -1 */
static int RemoveRuns(const slst_side *side, const uint16_t *src, int src_length, uint16_t *dst, int most) {
  const uint16_t *at;
  slst_run run;
  int i, next, length;

  at = side->words;
  next = 0;
  length = 0;
  for (i=0;i<side->run_count;i++) {
    at += RunAt(at, side->end, &run);
    if (run.place < next || run.place + run.count > src_length) { return -1; }
    if ((length = Keep(src, next, run.place, dst, length, most)) < 0) { return -1; }
    next = run.place + run.count;
  }
  return Keep(src, next, src_length, dst, length, most);
}

/* the side's runs put into dst at their places; its length then, or -1 */
static int InsertRuns(const slst_side *side, uint16_t *dst, int length, int most) {
  const uint16_t *at;
  slst_run run;
  int i;

  at = side->words;
  for (i=0;i<side->run_count;i++) {
    at += RunAt(at, side->end, &run);
    if (length + run.count > most || run.place > length) { return -1; }
    memmove(&dst[run.place + run.count], &dst[run.place], (length - run.place)*sizeof(uint16_t));
    memcpy(&dst[run.place], run.ids, run.count*sizeof(uint16_t));
    length += run.count;
  }
  return length;
}

int SlstWideApply(const uint16_t *words, int length, const uint16_t *src, int src_length, uint16_t *dst,
  int most, int dir) {
  slst_side removes, adds, *take, *put;
  int at, kept;

  at = ReadSide(words, length, 0, &removes);
  if (at < 0 || ReadSide(words, length, at, &adds) < 0) { return -1; }
  take = dir == SLST_WIDE_FORWARD ? &removes : &adds;
  put = dir == SLST_WIDE_FORWARD ? &adds : &removes;
  kept = RemoveRuns(take, src, src_length, dst, most);
  return kept < 0 ? -1 : InsertRuns(put, dst, kept, most);
}
