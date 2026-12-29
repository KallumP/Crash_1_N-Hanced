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

static level_polygon pillar_front() {
  return triangle({ 1600, -200, 2000 }, { 1488, 500, 2352 }, { 1600, 500, 2000 });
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
  const level_polygon beside = triangle({ 1900, -200, 2000 }, { 1900, 500, 2400 }, { 1900, 500, 2000 });

  ASSERT_EQ(1u, BoulderPillarBack(&PILLAR, { beside, pillar_front() }).size());
}

UTEST(boulder_walls, a_wall_above_the_pillar_is_not_the_pillars) {
  const level_polygon above = triangle({ 1600, 500, 2000 }, { 1488, 900, 2352 }, { 1600, 900, 2000 });

  ASSERT_EQ(1u, BoulderPillarBack(&PILLAR, { above, pillar_front() }).size());
}

/* one of boulder dash's cave's: a side's corners are 420 and 365 from its middle */
static const boulder_pillar UNEVEN_PILLAR = { { 9289, -2586, 109793 }, 420 };

static level_polygon uneven_pillar_front() {
  return triangle({ 8869, -2586, 109793 }, { 9021, -2586, 110041 }, { 8869, -2986, 109793 });
}

UTEST(boulder_walls, an_uneven_pillar_has_a_back) {
  ASSERT_EQ(1u, BoulderPillarBack(&UNEVEN_PILLAR, { uneven_pillar_front() }).size());
}

UTEST(boulder_walls, a_shafts_wall_facing_the_pillar_is_not_the_pillars) {
  const level_polygon shaft = triangle({ 1600, 500, 2000 }, { 1488, 500, 2352 }, { 1600, -200, 2000 });

  ASSERT_EQ(0u, BoulderPillarBack(&PILLAR, { shaft }).size());
}

UTEST(boulder_walls, a_pillars_front_can_start_a_little_behind_its_middle) {
  const level_polygon front = triangle({ 1600, -200, 1970 }, { 1488, 500, 2352 }, { 1600, 500, 1970 });

  ASSERT_EQ(1u, BoulderPillarBack(&PILLAR, { front }).size());
}

/* its far lip is 100 to the right of its near one, and lower: from 400 down to 300 */
static const boulder_pit PIT = { { 1000, 0, 800, 600 }, { 1000, 0, 800, 600 }, { 3000, 100, 900, 350 } };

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

/* 2400 across, its lips level with each other */
static const boulder_pit LONG_PIT = { { 0, 0, 2400, 600 }, { 0, 0, 2400, 600 }, { 4000, 0, 2400, 600 } };
static const boulder_pillar LONG_PITS_PILLAR = { { 1200, 600, 2000 }, 600 };

/* with a wall 500 deep under its near lip */
static level_polygons long_pit_with(level_polygons sides) {
  sides.push_back(triangle({ 0, 600, 0 }, { 2400, 600, 0 }, { 0, 600, -400 }));
  sides.push_back(triangle({ 0, 600, 4000 }, { 2400, 600, 4000 }, { 0, 600, 4400 }));
  sides.push_back(triangle({ 0, 600, 0 }, { 400, 600, 0 }, { 400, 100, 0 }));
  return sides;
}

static level_polygons sides_behind(const level_polygons &sides) {
  return BoulderPitSides(&LONG_PIT, { LONG_PITS_PILLAR }, long_pit_with(sides));
}

/* 200 deep, and lower further on */
static level_polygon left_side() {
  return triangle({ 0, 700, 1000 }, { 0, 500, 1000 }, { 0, 660, 1400 });
}

UTEST(boulder_walls, a_pits_side_is_as_deep_as_its_near_wall) {
  const level_polygons behind = sides_behind({ left_side() });

  ASSERT_EQ(1u, behind.size());
  ASSERT_EQ(500, behind[0].corners[1].y - behind[0].corners[2].y);
}

UTEST(boulder_walls, a_pits_side_follows_the_top_of_the_one_there) {
  const level_polygons behind = sides_behind({ left_side() });

  ASSERT_EQ(1u, behind.size());
  ASSERT_EQ(700, behind[0].corners[0].y);
  ASSERT_EQ(1000, behind[0].corners[0].z);
  ASSERT_EQ(660, behind[0].corners[1].y);
  ASSERT_EQ(1400, behind[0].corners[1].z);
}

UTEST(boulder_walls, a_pits_left_side_is_just_left_of_the_one_there) {
  const level_polygons behind = sides_behind({ left_side() });

  ASSERT_EQ(1u, behind.size());
  ASSERT_EQ(-BOULDER_SIDE_BEHIND, behind[0].corners[0].x);
}

UTEST(boulder_walls, a_pits_right_side_is_just_right_of_the_one_there) {
  const level_polygon right_side = triangle({ 2400, 700, 1000 }, { 2400, 700, 1400 }, { 2400, 500, 1000 });
  const level_polygons behind = sides_behind({ right_side });

  ASSERT_EQ(1u, behind.size());
  ASSERT_EQ(2400 + BOULDER_SIDE_BEHIND, behind[0].corners[0].x);
}

UTEST(boulder_walls, a_pits_left_side_right_of_its_middle_gets_one_left_of_it) {
  const level_polygons behind = sides_behind({ triangle({ 1600, 700, 600 }, { 1600, 500, 600 }, { 1600, 700, 1000 }) });

  ASSERT_EQ(1u, behind.size());
  ASSERT_EQ(1600 - BOULDER_SIDE_BEHIND, behind[0].corners[0].x);
}

UTEST(boulder_walls, a_pits_side_of_many_polygons_gets_one_behind_it) {
  const level_polygon lower = triangle({ 0, 500, 1000 }, { 0, 460, 1400 }, { 0, 660, 1400 });

  ASSERT_EQ(1u, sides_behind({ left_side(), lower }).size());
}

UTEST(boulder_walls, a_pits_side_in_two_parts_gets_one_behind_the_upper) {
  const level_polygon lower_part = triangle({ 0, 500, 1008 }, { 0, 300, 1008 }, { 0, 500, 1408 });
  const level_polygons behind = sides_behind({ left_side(), lower_part });

  ASSERT_EQ(1u, behind.size());
  ASSERT_EQ(700, behind[0].corners[0].y);
}

UTEST(boulder_walls, a_wall_above_the_path_gets_none_behind_it) {
  const level_polygon bank = triangle({ 0, 1200, 1800 }, { 0, 1200, 2200 }, { 0, 700, 1800 });

  ASSERT_EQ(1u, sides_behind({ bank, left_side() }).size());
}

UTEST(boulder_walls, a_wall_past_the_pit_gets_none_behind_it) {
  const level_polygon past = triangle({ 0, 700, 4000 }, { 0, 700, 4400 }, { 0, 500, 4000 });

  ASSERT_EQ(1u, sides_behind({ past, left_side() }).size());
}

UTEST(boulder_walls, a_pillars_side_gets_none_behind_it) {
  const level_polygon pillars = triangle({ 1800, 600, 2000 }, { 1688, 600, 2352 }, { 1800, -200, 2000 });

  ASSERT_EQ(1u, sides_behind({ pillars, left_side() }).size());
}

UTEST(boulder_walls, a_half_pillar_against_the_near_wall_gets_none_behind_it) {
  const level_polygon half_pillars = triangle({ 1800, 600, 0 }, { 1688, 600, 352 }, { 1800, -200, 0 });

  ASSERT_EQ(1u, sides_behind({ half_pillars, left_side() }).size());
}

/* a tile further on than left_side ends, and one to the right */
static level_polygon left_side_past_a_step() {
  return triangle({ 400, 700, 1800 }, { 400, 500, 1800 }, { 400, 700, 2200 });
}

UTEST(boulder_walls, a_pits_sides_a_tile_apart_are_joined) {
  const level_polygons behind = sides_behind({ left_side(), left_side_past_a_step() });

  ASSERT_EQ(3u, behind.size());
  ASSERT_EQ(0 - BOULDER_SIDE_BEHIND, behind[2].corners[0].x);
  ASSERT_EQ(660, behind[2].corners[0].y);
  ASSERT_EQ(1400, behind[2].corners[0].z);
  ASSERT_EQ(400 - BOULDER_SIDE_BEHIND, behind[2].corners[1].x);
  ASSERT_EQ(700, behind[2].corners[1].y);
  ASSERT_EQ(1800, behind[2].corners[1].z);
}

UTEST(boulder_walls, a_pits_sides_overlapping_a_little_are_not_joined) {
  const level_polygon overlapping = triangle({ 0, 660, 1368 }, { 0, 460, 1368 }, { 0, 660, 1800 });
  const level_polygon further = triangle({ 0, 660, 1800 }, { 0, 460, 1800 }, { 0, 660, 2200 });

  ASSERT_EQ(3u, sides_behind({ left_side(), overlapping, further }).size());
}

UTEST(boulder_walls, a_pits_last_side_is_joined_to_its_far_lip) {
  const level_polygons behind = sides_behind({ triangle({ 0, 700, 3200 }, { 0, 500, 3200 }, { 0, 700, 3600 }) });

  ASSERT_EQ(2u, behind.size());
  ASSERT_EQ(3600, behind[1].corners[0].z);
  ASSERT_EQ(4000, behind[1].corners[1].z);
  ASSERT_EQ(600, behind[1].corners[1].y);
}

UTEST(boulder_walls, a_pits_near_lip_is_joined_to_its_first_side) {
  const level_polygons behind = sides_behind({ triangle({ 400, 700, 400 }, { 400, 500, 400 }, { 400, 700, 800 }) });

  ASSERT_EQ(2u, behind.size());
  ASSERT_EQ(0 - BOULDER_SIDE_BEHIND, behind[1].corners[0].x);
  ASSERT_EQ(600, behind[1].corners[0].y);
  ASSERT_EQ(0, behind[1].corners[0].z);
  ASSERT_EQ(400 - BOULDER_SIDE_BEHIND, behind[1].corners[1].x);
  ASSERT_EQ(700, behind[1].corners[1].y);
  ASSERT_EQ(400, behind[1].corners[1].z);
}

UTEST(boulder_walls, a_side_under_a_high_wall_hangs_from_the_paths_height) {
  const level_polygons behind = sides_behind({ triangle({ 0, 3000, 1000 }, { 0, 100, 1000 }, { 0, 3000, 1400 }) });

  ASSERT_EQ(1u, behind.size());
  ASSERT_EQ(600, behind[0].corners[0].y);
}
