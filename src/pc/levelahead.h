#ifndef _PC_LEVELAHEAD_H_
#define _PC_LEVELAHEAD_H_

#include "common.h"
#include "ns.h"

/*
 * the level ahead of a player's eyes (pc). a zone has only the worlds the
 * game's own camera sees from it: seen through the eye (firstperson.h),
 * looking another way, the level stops where those do. so the worlds of the
 * zones next to the eye's are drawn too
 */
#define LEVEL_AHEAD_WORLDS_MAX  64 /* 8 neighbouring zones of 8 worlds */
#define LEVEL_AHEAD_PASS_WORLDS 8  /* a polygon's id has 3 bits for its world */

typedef struct {
  eid_t worlds[LEVEL_AHEAD_WORLDS_MAX];
  int count;
} level_ahead_worlds;

static inline int LevelAheadHasWorld(const eid_t *worlds, int count, eid_t world) {
  int i;

  for (i=0;i<count;i++) {
    if (worlds[i] == world) { return 1; }
  }
  return 0;
}

/* adds a neighbouring zone's worlds that the eye's own zone hasn't got, each once */
static inline void LevelAheadAddZone(
  level_ahead_worlds *ahead,
  const eid_t *own,
  int own_count,
  const eid_t *theirs,
  int their_count) {
  int i;

  for (i=0;i<their_count;i++) {
    if (ahead->count == LEVEL_AHEAD_WORLDS_MAX) { return; }
    if (LevelAheadHasWorld(own, own_count, theirs[i])) { continue; }
    if (LevelAheadHasWorld(ahead->worlds, ahead->count, theirs[i])) { continue; }
    ahead->worlds[ahead->count++] = theirs[i];
  }
}

/* how many of count worlds the pass starting at the one at first draws */
static inline int LevelAheadPassSize(int count, int first) {
  if (count - first > LEVEL_AHEAD_PASS_WORLDS) { return LEVEL_AHEAD_PASS_WORLDS; }
  return count - first;
}

/* in the game (levelahead_game.c): once the eye's own zone's worlds are drawn, with what drew them */
extern void LevelAheadDraw(void (*draw_zones_worlds)(void *ot), void *ot);

#endif /* _PC_LEVELAHEAD_H_ */
