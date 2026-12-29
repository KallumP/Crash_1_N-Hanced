#include "utest.h"
#include "pc/boulder_walls.h"

static level_polygon triangle(vec a, vec b, vec c) {
  level_polygon polygon = { 0 };

  polygon.corners[0] = a;
  polygon.corners[1] = b;
  polygon.corners[2] = c;
  return polygon;
}

static const boulder_pillar PILLAR = { { 1000, 500, 2000 }, 600 };

/* on the front of PILLAR's side, which faces the level's own camera */
static level_polygon pillar_front() {
  return triangle({ 1600, 500, 2000 }, { 1488, 500, 2352 }, { 1600, -200, 2000 });
}

UTEST(boulder_walls, a_pillars_back_is_its_front_turned_half_way_round) {
  const level_polygons back = BoulderPillarBack(&PILLAR, { pillar_front() });

  ASSERT_EQ(1u, back.size());
  ASSERT_EQ(512, back[0].corners[1].x);
  ASSERT_EQ(500, back[0].corners[1].y);
  ASSERT_EQ(1648, back[0].corners[1].z);
}

UTEST(boulder_walls, a_pillars_back_looks_like_its_front) {
  level_polygon front = pillar_front();
  level_polygons back;

  front.colors[2].g = 77;
  front.texture.r = 12;
  front.texture_page = 34;
  back = BoulderPillarBack(&PILLAR, { front });
  ASSERT_EQ(1u, back.size());
  ASSERT_EQ(77, back[0].colors[2].g);
  ASSERT_EQ(12, back[0].texture.r);
  ASSERT_EQ(34u, back[0].texture_page);
}

UTEST(boulder_walls, a_pillars_top_has_no_back) {
  const level_polygon top = triangle({ 1600, 500, 2000 }, { 1488, 500, 2352 }, { 1184, 500, 2576 });

  ASSERT_EQ(1u, BoulderPillarBack(&PILLAR, { top, pillar_front() }).size());
}

UTEST(boulder_walls, a_wall_away_from_the_pillars_rim_is_not_the_pillars) {
  const level_polygon beside = triangle({ 1900, 500, 2000 }, { 1900, 500, 2400 }, { 1900, -200, 2000 });

  ASSERT_EQ(1u, BoulderPillarBack(&PILLAR, { beside, pillar_front() }).size());
}

UTEST(boulder_walls, a_wall_above_the_pillar_is_not_the_pillars) {
  const level_polygon above = triangle({ 1600, 900, 2000 }, { 1488, 900, 2352 }, { 1600, 500, 2000 });

  ASSERT_EQ(1u, BoulderPillarBack(&PILLAR, { above, pillar_front() }).size());
}

/* its far lip is 100 to the right of its near one, and lower: from 400 down to 300 */
static const boulder_pit PIT = { { 1000, 0, 800, 600 }, { 3000, 100, 900, 350 } };

static level_polygon near_floor() {
  return triangle({ 0, 600, 1000 }, { 800, 600, 1000 }, { 0, 600, 600 });
}

static level_polygon far_floor() {
  return triangle({ 100, 400, 3000 }, { 900, 300, 3000 }, { 100, 400, 3400 });
}

static level_polygon near_wall() {
  return triangle({ 0, 600, 1000 }, { 400, 600, 1000 }, { 400, 100, 1000 });
}

static level_polygons far_wall_with(level_polygon polygon) {
  return BoulderPitFarWall(&PIT, { near_floor(), far_floor(), near_wall(), polygon });
}

UTEST(boulder_walls, a_pits_far_wall_hangs_from_its_far_lip) {
  const level_polygons wall = BoulderPitFarWall(&PIT, { near_floor(), far_floor(), near_wall() });

  ASSERT_EQ(1u, wall.size());
  ASSERT_EQ(100, wall[0].corners[0].x);
  ASSERT_EQ(400, wall[0].corners[0].y);
}

UTEST(boulder_walls, a_pits_far_wall_follows_its_far_lips_slope) {
  const level_polygons wall = BoulderPitFarWall(&PIT, { near_floor(), far_floor(), near_wall() });

  ASSERT_EQ(1u, wall.size());
  ASSERT_EQ(500, wall[0].corners[1].x);
  ASSERT_EQ(350, wall[0].corners[1].y);
}

UTEST(boulder_walls, a_pits_far_wall_is_as_deep_as_its_near_one) {
  const level_polygons wall = BoulderPitFarWall(&PIT, { near_floor(), far_floor(), near_wall() });

  ASSERT_EQ(1u, wall.size());
  ASSERT_EQ(500, wall[0].corners[1].y - wall[0].corners[2].y);
  ASSERT_EQ(3000, wall[0].corners[2].z);
}

UTEST(boulder_walls, a_pits_far_walls_top_is_under_the_lips_ragged_edge) {
  const level_polygons wall = BoulderPitFarWall(&PIT, { near_floor(), far_floor(), near_wall() });

  ASSERT_EQ(1u, wall.size());
  ASSERT_EQ(3000 + BOULDER_LIP_OVERHANG, wall[0].corners[0].z);
}

UTEST(boulder_walls, a_pits_far_wall_looks_like_its_near_one) {
  level_polygon painted = near_wall();
  level_polygons wall;

  painted.colors[0].b = 55;
  painted.texture_page = 66;
  wall = BoulderPitFarWall(&PIT, { near_floor(), far_floor(), painted });
  ASSERT_EQ(1u, wall.size());
  ASSERT_EQ(55, wall[0].colors[0].b);
  ASSERT_EQ(66u, wall[0].texture_page);
}

UTEST(boulder_walls, a_wall_beside_the_path_is_not_the_pits) {
  ASSERT_EQ(1u, far_wall_with(triangle({ 800, 600, 1000 }, { 1200, 600, 1000 }, { 800, 100, 1000 })).size());
}

UTEST(boulder_walls, a_wall_above_the_near_lip_is_not_the_pits) {
  ASSERT_EQ(1u, far_wall_with(triangle({ 0, 1200, 1000 }, { 400, 1200, 1000 }, { 0, 600, 1000 })).size());
}

UTEST(boulder_walls, a_pits_side_wall_is_not_its_near_one) {
  ASSERT_EQ(1u, far_wall_with(triangle({ 0, 600, 1000 }, { 0, 600, 1400 }, { 0, 100, 1000 })).size());
}

UTEST(boulder_walls, a_pit_without_its_far_lip_gets_no_wall) {
  ASSERT_EQ(0u, BoulderPitFarWall(&PIT, { near_floor(), near_wall() }).size());
}
