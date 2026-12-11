#ifndef _PC_LEVELAHEAD_H_
#define _PC_LEVELAHEAD_H_

#include "common.h"
#include "ns.h"

/*
 * the level ahead of a player's eyes (pc). a zone has only the worlds the
 * game's own camera sees from it: seen through the eye (firstperson.h),
 * looking another way, the level stops where those do. so the worlds of the
 * zones near the eye's are drawn too
 */
#define LEVEL_AHEAD_NAMES_MAX   64 /* the worlds, or the zones, near the eye's */
#define LEVEL_AHEAD_PASS_WORLDS 8  /* a polygon's id has 3 bits for its world */

/* the names of worlds, or of zones */
typedef struct {
  eid_t names[LEVEL_AHEAD_NAMES_MAX];
  int count;
} level_ahead_list;

static inline int LevelAheadHasName(const eid_t *names, int count, eid_t name) {
  int i;

  for (i=0;i<count;i++) {
    if (names[i] == name) { return 1; }
  }
  return 0;
}

/* adds a neighbouring zone's names (theirs) that aren't already known, each once */
static inline void LevelAheadAddNew(
  level_ahead_list *ahead,
  const eid_t *known,
  int known_count,
  const eid_t *theirs,
  int their_count) {
  int i;

  for (i=0;i<their_count;i++) {
    if (ahead->count == LEVEL_AHEAD_NAMES_MAX) { return; }
    if (LevelAheadHasName(known, known_count, theirs[i])) { continue; }
    if (LevelAheadHasName(ahead->names, ahead->count, theirs[i])) { continue; }
    ahead->names[ahead->count++] = theirs[i];
  }
}

/* how many of count worlds the pass starting at the one at first draws */
static inline int LevelAheadPassSize(int count, int first) {
  if (count - first > LEVEL_AHEAD_PASS_WORLDS) { return LEVEL_AHEAD_PASS_WORLDS; }
  return count - first;
}

/*
 * the boulder levels' zones are short and their own camera looks back at the
 * player: through the eye, looking ahead, the level would end and crates
 * appear a few steps away. so there both reach further than on other levels
 */
static inline int LevelAheadIsBoulderLevel(lid_t lid) {
  return lid == LID_BOULDERS || lid == LID_BOULDERDASH;
}

/* how many zones away from the eye's the worlds drawn through it reach */
static inline int LevelAheadWorldSteps(lid_t lid) {
  if (LevelAheadIsBoulderLevel(lid)) { return 2; }
  return 1;
}

/* how many zones away from the current one objects are made: the game itself makes the next ones' */
static inline int LevelAheadObjectSteps(int first_person_on, lid_t lid) {
  if (first_person_on && LevelAheadIsBoulderLevel(lid)) { return 3; }
  return 1;
}

/* in the game (levelahead_game.c): once the eye's own zone's worlds are drawn, with what drew them */
extern void LevelAheadDraw(void (*draw_zones_worlds)(void *ot), void *ot);
/* once a game frame, after the game makes its own zones' objects */
extern void LevelAheadMakeObjects(void);
/* when the level restarts: the game ends only its own zones' objects */
extern void LevelAheadEndObjects(void);

#endif /* _PC_LEVELAHEAD_H_ */
