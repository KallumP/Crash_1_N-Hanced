#include <algorithm>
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

static const level_polygons &level_of(lid_t lid) {
  static const level_polygons boulders = read_level(LID_BOULDERS);
  static const level_polygons boulder_dash = read_level(LID_BOULDERDASH);

  return lid == LID_BOULDERS ? boulders : boulder_dash;
}

#define SKIP_WITHOUT_FILES(lid) \
  if (level_of(lid).empty()) { UTEST_SKIP("no streams/"); }

/* where along the level the first pit with no far wall starts, or 0 */
static int32_t pit_without_far_wall(lid_t lid) {
  for (const boulder_pit &pit : BoulderPits(lid)) {
    if (BoulderPitFarWall(&pit, level_of(lid)).empty()) { return pit.near_lip.z; }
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

static int32_t pit_without_sides(lid_t lid) {
  for (const boulder_pit &pit : BoulderPits(lid)) {
    if (BoulderPitSides(&pit, BoulderPillars(lid), level_of(lid)).empty()) { return pit.near_lip.z; }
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

UTEST(boulder_levels, another_level_has_no_pits) {
  ASSERT_TRUE(BoulderPits(LID_NSANITYBEACH).empty());
}

UTEST(boulder_levels, another_level_has_no_pillars) {
  ASSERT_TRUE(BoulderPillars(LID_NSANITYBEACH).empty());
}
