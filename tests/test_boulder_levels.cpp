#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include "utest.h"
#include "pc/borrow.h"
#include "pc/boulder_walls.h"

/* the walls made for the real levels' files (streams/), skipped without them */

#define WORLD_ENTRY_TYPE 3

static void add_worlds_polygons(level_polygons *polygons, entry *world) {
  const wgeo_header *header;
  const wgeo_polygon *worlds_polygons;

  BorrowItemsToPointers(world);
  header = reinterpret_cast<wgeo_header*>(world->items[0]);
  worlds_polygons = reinterpret_cast<wgeo_polygon*>(world->items[1]);
  if (header->is_backdrop) { return; }
  for (uint32_t i=0;i<header->poly_count;i++)
    polygons->push_back(
      LevelPolygonOf(header, reinterpret_cast<wgeo_vertex*>(world->items[2]), &worlds_polygons[i]));
}

static level_polygons read_level(lid_t lid) {
  level_polygons polygons;
  char nsd[64], nsf[64];
  uint8_t *pages;
  size_t size, at;
  entry *found;
  page *pg;

  snprintf(nsd, sizeof(nsd), "streams/s%07x.nsd", lid);
  snprintf(nsf, sizeof(nsf), "streams/s%07x.nsf", lid);
  pages = BorrowReadLevelPages(nsd, nsf, &size);
  if (!pages) { return polygons; }
  for (at=0;(pg = BorrowNextPage(pages, size, &at));) {
    for (uint32_t i=0;BorrowIsEntryPage(pg) && i<pg->entry_count;i++) {
      found = BorrowPageEntry(pg, i, sizeof(entry));
      if (found && found->type == WORLD_ENTRY_TYPE) { add_worlds_polygons(&polygons, found); }
    }
  }
  free(pages);
  return polygons;
}

static const boulder_level &level_of(lid_t lid) {
  static const boulder_level boulders = BoulderLevelOf(read_level(LID_BOULDERS));
  static const boulder_level boulder_dash = BoulderLevelOf(read_level(LID_BOULDERDASH));

  return lid == LID_BOULDERS ? boulders : boulder_dash;
}

#define SKIP_WITHOUT_FILES(lid) \
  if (level_of(lid).polygons.empty()) { UTEST_SKIP("no streams/"); }

static boulder_pit_walls walls_of(const boulder_pit &pit, lid_t lid) {
  return BoulderPitWalls(&pit, BoulderPillars(lid), level_of(lid));
}

/* where along the level the first pit with no far wall starts, or 0 */
static int32_t pit_without_far_wall(lid_t lid) {
  for (const boulder_pit &pit : BoulderPits(lid)) {
    if (walls_of(pit, lid).far_wall.empty()) { return pit.near_lip.z; }
  }
  return 0;
}

UTEST(boulder_levels, every_pit_in_boulders_has_a_far_wall) {
  SKIP_WITHOUT_FILES(LID_BOULDERS);
  ASSERT_EQ(0, pit_without_far_wall(LID_BOULDERS));
}

UTEST(boulder_levels, every_pit_in_boulder_dash_has_a_far_wall) {
  SKIP_WITHOUT_FILES(LID_BOULDERDASH);
  ASSERT_EQ(0, pit_without_far_wall(LID_BOULDERDASH));
}

/* whether a wall that runs across the path covers a point of it, seen from in front */
static bool is_covering(const level_polygon &polygon, int32_t x, int32_t y) {
  bool is_left_of_an_edge = false, is_right_of_an_edge = false;

  for (int i=0;i<3;i++) {
    const vec &from = polygon.corners[i], &to = polygon.corners[(i + 1) % 3];
    const int64_t side = int64_t(to.x - from.x) * (y - from.y) - int64_t(to.y - from.y) * (x - from.x);
    is_left_of_an_edge |= side > 0;
    is_right_of_an_edge |= side < 0;
  }
  return !(is_left_of_an_edge && is_right_of_an_edge);
}

/* the far walls' tops are uneven, and their bottoms fade to black */
#define SOLID_FROM_DEPTH 400
#define SOLID_TO_DEPTH 1200

static bool has_hole(const level_polygons &far_wall, const boulder_lip &lip) {
  for (int32_t depth=SOLID_FROM_DEPTH;depth<=SOLID_TO_DEPTH;depth+=100) {
    for (int32_t across=50;across<BOULDER_PATH_WIDTH;across+=100) {
      const bool is_covered = std::any_of(far_wall.begin(), far_wall.end(), [&](const level_polygon &polygon) {
        return is_covering(polygon, lip.left + across, lip.y - depth);
      });
      if (!is_covered) { return true; }
    }
  }
  return false;
}

/* where along the level the first pit with a hole in its far wall starts, or 0 */
static int32_t pit_with_a_hole_in_its_far_wall(lid_t lid) {
  for (const boulder_pit &pit : BoulderPits(lid)) {
    if (has_hole(walls_of(pit, lid).far_wall, pit.far_lip)) { return pit.near_lip.z; }
  }
  return 0;
}

UTEST(boulder_levels, no_far_wall_in_boulders_has_a_hole) {
  SKIP_WITHOUT_FILES(LID_BOULDERS);
  ASSERT_EQ(0, pit_with_a_hole_in_its_far_wall(LID_BOULDERS));
}

UTEST(boulder_levels, no_far_wall_in_boulder_dash_has_a_hole) {
  SKIP_WITHOUT_FILES(LID_BOULDERDASH);
  ASSERT_EQ(0, pit_with_a_hole_in_its_far_wall(LID_BOULDERDASH));
}

static int32_t pit_without_sides(lid_t lid) {
  for (const boulder_pit &pit : BoulderPits(lid)) {
    if (walls_of(pit, lid).sides.empty()) { return pit.near_lip.z; }
  }
  return 0;
}

UTEST(boulder_levels, every_pit_in_boulders_has_sides) {
  SKIP_WITHOUT_FILES(LID_BOULDERS);
  ASSERT_EQ(0, pit_without_sides(LID_BOULDERS));
}

UTEST(boulder_levels, every_pit_in_boulder_dash_has_sides) {
  SKIP_WITHOUT_FILES(LID_BOULDERDASH);
  ASSERT_EQ(0, pit_without_sides(LID_BOULDERDASH));
}

#define FAR_ABOVE 700

/* where along the level the first pit with a piece of side wall far above it starts, or 0 */
static int32_t pit_with_a_side_above_it(lid_t lid) {
  for (const boulder_pit &pit : BoulderPits(lid)) {
    const int32_t higher_lip = std::max(pit.near_lip.y, pit.far_lip.y);
    for (const level_polygon &polygon : walls_of(pit, lid).sides) {
      const vec *corners = polygon.corners;
      if (std::min({ corners[0].y, corners[1].y, corners[2].y }) > higher_lip + FAR_ABOVE) { return pit.near_lip.z; }
    }
  }
  return 0;
}

UTEST(boulder_levels, no_side_in_boulder_dash_hangs_above_its_pit) {
  SKIP_WITHOUT_FILES(LID_BOULDERDASH);
  ASSERT_EQ(0, pit_with_a_side_above_it(LID_BOULDERDASH));
}

/* whether a wall crosses the line out from the pillar's middle at an angle, in degrees */
static bool is_wall_at(const boulder_pillar &pillar, const level_polygon &polygon, int angle) {
  const double radians = angle * M_PI / 180;
  double least = 360, most = -360;

  for (const vec &corner : polygon.corners) {
    const double x = corner.x - pillar.middle.x, z = corner.z - pillar.middle.z;
    const double turn = atan2(x * sin(radians) - z * cos(radians), x * cos(radians) + z * sin(radians));
    least = std::min(least, turn);
    most = std::max(most, turn);
  }
  return least <= 0 && most >= 0 && most - least < M_PI / 2;
}

/* how many of the 180 degrees behind a pillar have a wall */
static int degrees_walled_behind(const boulder_pillar &pillar, lid_t lid) {
  const level_polygons back = BoulderPillarBack(&pillar, level_of(lid).polygons);
  int walled = 0;

  for (int angle=-180;angle<0;angle++) {
    for (const level_polygon &polygon : back) {
      if (is_wall_at(pillar, polygon, angle)) { walled++; break; }
    }
  }
  return walled;
}

/* boulder dash's last: its front is missing a panel, where its shaft touches it */
#define LEAST_DEGREES_WALLED 140

/* where along the level the first pillar with a hole behind it is, or 0 */
static int32_t pillar_without_back(lid_t lid) {
  for (const boulder_pillar &pillar : BoulderPillars(lid)) {
    if (degrees_walled_behind(pillar, lid) < LEAST_DEGREES_WALLED) { return pillar.middle.z; }
  }
  return 0;
}

UTEST(boulder_levels, every_pillar_in_boulders_is_walled_all_the_way_round) {
  SKIP_WITHOUT_FILES(LID_BOULDERS);
  ASSERT_EQ(0, pillar_without_back(LID_BOULDERS));
}

UTEST(boulder_levels, every_pillar_in_boulder_dash_is_walled_all_the_way_round) {
  SKIP_WITHOUT_FILES(LID_BOULDERDASH);
  ASSERT_EQ(0, pillar_without_back(LID_BOULDERDASH));
}

UTEST(boulder_levels, every_wall_in_boulders_makes_a_world) {
  const size_t pits = BoulderPits(LID_BOULDERS).size(), pillars = BoulderPillars(LID_BOULDERS).size();

  SKIP_WITHOUT_FILES(LID_BOULDERS);
  ASSERT_EQ(pits * 2 + pillars, BoulderMissingWalls(LID_BOULDERS, level_of(LID_BOULDERS).polygons).size());
}

UTEST(boulder_levels, another_level_has_no_pits) {
  ASSERT_TRUE(BoulderPits(LID_NSANITYBEACH).empty());
}

UTEST(boulder_levels, another_level_has_no_pillars) {
  ASSERT_TRUE(BoulderPillars(LID_NSANITYBEACH).empty());
}
