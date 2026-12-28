#ifndef _PC_LEVELAHEAD_H_
#define _PC_LEVELAHEAD_H_

#include "common.h"
#include "ns.h"

/*
 * the objects of the level ahead of a player's look (pc). the game makes those
 * of the zones next to the current one: on a level with short zones, seen
 * through the eye (firstperson.h), they'd appear a few steps away
 */
#define LEVEL_AHEAD_NAMES_MAX 64 /* the most a level has is 39 worlds and 63 zones */
#define LEVEL_AHEAD_PASS_WORLDS 8 /* a polygon's id has 3 bits for its world */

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

static inline int LevelAheadIsListed(const level_ahead_list *list, eid_t name) {
  return LevelAheadHasName(list->names, list->count, name);
}

/* adds the names that aren't already known or listed, each once */
static inline void LevelAheadAddNew(
  level_ahead_list *list,
  const eid_t *known,
  int known_count,
  const eid_t *names,
  int count) {
  int i;

  for (i=0;i<count;i++) {
    if (list->count == LEVEL_AHEAD_NAMES_MAX) { return; }
    if (LevelAheadHasName(known, known_count, names[i])) { continue; }
    if (LevelAheadHasName(list->names, list->count, names[i])) { continue; }
    list->names[list->count++] = names[i];
  }
}

static inline void LevelAheadAddName(level_ahead_list *list, eid_t name) {
  LevelAheadAddNew(list, 0, 0, &name, 1);
}

/* the polygons drawn through the eye have a buffer of a fixed size: room in it for the biggest level, and its objects */
#define LEVEL_AHEAD_POLYGONS_MAX 72000

/* whether a world is drawn when that many polygons already are */
static inline int LevelAheadWorldFits(uint32_t polygons, uint32_t world_polygons) {
  return polygons + world_polygons <= LEVEL_AHEAD_POLYGONS_MAX;
}

/*
 * whether a world is drawn through the eye. a backdrop is behind everything
 * wherever the eye is, so another part of the level's would show here too
 */
static inline int LevelAheadShowsWorld(int zone_is_near, int is_backdrop) {
  return zone_is_near || !is_backdrop;
}

#define LEVEL_AHEAD_NEIGHBORS_MAX 8

/* fills names with a zone's neighbours, itself among them; returns how many */
typedef int (*level_ahead_neighbors)(eid_t zone, eid_t *names);

/* the zones within that many steps of start, itself first, each once */
static inline void LevelAheadListWithin(
  level_ahead_list *zones,
  eid_t start,
  int steps,
  level_ahead_neighbors neighbors_of) {
  eid_t theirs[LEVEL_AHEAD_NEIGHBORS_MAX];
  int step, i, reached, their_count;

  zones->names[0] = start;
  zones->count = 1;
  for (step=0;step<steps;step++) {
    reached = zones->count;
    for (i=0;i<reached;i++) {
      their_count = neighbors_of(zones->names[i], theirs);
      LevelAheadAddNew(zones, 0, 0, theirs, their_count);
    }
  }
}

/*
 * of the zones objects were made for, those whose objects are to end: no
 * longer far off, and not near the current zone, as the game ends those itself
 */
static inline void LevelAheadListLeftBehind(
  level_ahead_list *left,
  const level_ahead_list *made,
  const level_ahead_list *far,
  const level_ahead_list *near) {
  eid_t name;
  int i;

  left->count = 0;
  for (i=0;i<made->count;i++) {
    name = made->names[i];
    if (LevelAheadHasName(far->names, far->count, name)) { continue; }
    if (LevelAheadHasName(near->names, near->count, name)) { continue; }
    left->names[left->count++] = name;
  }
}

/*
 * how deep in front of the eye the level is drawn: as deep as an object can be
 * (SwRotTrans), 160 crates. past that it's a few pixels, and the longest levels
 * go on for another 500 crates
 */
#define LEVEL_AHEAD_DEPTH_MAX 0xFFFF

/* whether any of a world, radius round a point that deep, is near enough to draw */
static inline int LevelAheadReaches(int32_t depth, int32_t radius) {
  return depth - radius <= LEVEL_AHEAD_DEPTH_MAX;
}

/* how many of count worlds the pass starting at the one at first draws */
static inline int LevelAheadPassSize(int count, int first) {
  if (count - first > LEVEL_AHEAD_PASS_WORLDS) { return LEVEL_AHEAD_PASS_WORLDS; }
  return count - first;
}

static inline int LevelAheadIsBoulderLevel(lid_t lid) {
  return lid == LID_BOULDERS || lid == LID_BOULDERDASH;
}

/* the game itself makes the objects of the zones next to the current one */
#define LEVEL_AHEAD_GAMES_OWN_STEPS 1

/*
 * how many zones away from the current one objects are made. the boulder
 * levels' zones are short and their own camera looks back at the player:
 * looking ahead, crates would appear a few steps away
 */
static inline int LevelAheadObjectSteps(int first_person_applies, lid_t lid) {
  if (first_person_applies && LevelAheadIsBoulderLevel(lid)) { return 3; }
  return LEVEL_AHEAD_GAMES_OWN_STEPS;
}

/* in the game (levelahead_game.cpp): once the eye's own zone's worlds are drawn */
extern void LevelAheadDraw(void *ot);
/* when another level loads */
extern void LevelAheadForgetLevel(void);
/* once a game frame, after the game makes its own zones' objects */
extern void LevelAheadMakeObjects(void);
/* when the level restarts: the game ends only its own zones' objects */
extern void LevelAheadEndObjects(void);

#endif /* _PC_LEVELAHEAD_H_ */
