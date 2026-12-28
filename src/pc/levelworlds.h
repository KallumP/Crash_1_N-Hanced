#ifndef _PC_LEVELWORLDS_H_
#define _PC_LEVELWORLDS_H_

#include <cmath>
#include "levelahead.h"
#include "gfx/gte.h"
#include "gfx/picturecull.h"

/*
 * the level's worlds, seen from a player's look (pc). a zone has only the
 * worlds the game's own camera sees from it: looking another way, the level
 * stops where those do, so the rest of the level's are drawn too
 */
#define LEVEL_WORLDS_PASS_MAX     8 /* a polygon's id has 3 bits for its world */
#define LEVEL_WORLDS_POLYGONS_MAX 72000 /* the biggest level, castle machinery, has 61890 */
/* as deep as an object can be: 160 crates, where a crate is a few pixels */
#define LEVEL_WORLDS_DEPTH_MAX    GTE_SZ_MAX

typedef struct {
  eid_t name;
  uint32_t polygon_count;
  int is_backdrop;
  vec middle; /* of the sphere round it, in the level */
  int32_t radius;
} level_world;

typedef struct {
  level_world worlds[LEVEL_AHEAD_NAMES_MAX];
  int count;
  int some_left_out;
} level_worlds;

/* the worlds round the eye */
typedef struct {
  level_ahead_list own; /* its own zone's */
  uint32_t own_polygons;
  level_ahead_list near; /* the zones' next to it */
} level_worlds_here;

/* those to draw as well as the eye's own zone's */
typedef struct {
  level_ahead_list names;
  uint32_t total_polygons; /* the own zone's among them */
  int some_left_out; /* for want of room, not for being out of view */
} level_worlds_chosen;

typedef struct {
  vec low;
  vec high;
} level_box;

static inline void LevelBoxTakeIn(level_box *box, const vec *point) {
}

static inline int32_t LevelBoxRadius(const level_box *box) {
  return 0;
}

static inline void LevelWorldsAdd(level_worlds *level, const level_world *world) {
}

/* a backdrop shows from anywhere, so a far zone's would show here too */
static inline int LevelWorldIsShown(const level_world *world, int zone_is_near) {
  return 0;
}

/* near ones come first, to be kept if they don't all fit */
static inline void LevelWorldsChoose(
  const level_worlds *level,
  const level_worlds_here *here,
  int (*is_in_view)(const level_world *world),
  level_worlds_chosen *chosen) {
  chosen->names.count = 0;
  chosen->total_polygons = 0;
  chosen->some_left_out = 0;
}

/*
 * mist whitens a polygon's colour and not its texture, so past where it's
 * complete the level would show through it. fog to black hides both
 */
static inline int32_t LevelWorldsDepthMax(int in_fog, const rgb8 *fog_color, int32_t fog_complete_depth) {
  return 0;
}

static inline int LevelWorldIsNearEnough(int32_t depth, int32_t radius, int32_t depth_max) {
  return 0;
}

static inline int LevelWorldsPassCount(int count) {
  return 0;
}

static inline int LevelWorldsPassSize(int count, int pass) {
  return 0;
}

/* once the eye's own zone's worlds are drawn */
extern void LevelWorldsDraw(void *ot);
extern void LevelWorldsForgetLevel(void);

#endif /* _PC_LEVELWORLDS_H_ */
