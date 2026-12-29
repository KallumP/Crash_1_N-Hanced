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

  ASSERT_TRUE(BoulderPillarBack(&PILLAR, { top }).empty());
}

UTEST(boulder_walls, a_wall_away_from_the_pillars_rim_is_not_the_pillars) {
  const level_polygon beside = triangle({ 1900, -200, 2000 }, { 1900, 500, 2400 }, { 1900, 500, 2000 });

  ASSERT_TRUE(BoulderPillarBack(&PILLAR, { beside }).empty());
}

UTEST(boulder_walls, a_wall_above_the_pillar_is_not_the_pillars) {
  const level_polygon above = triangle({ 1600, 500, 2000 }, { 1488, 900, 2352 }, { 1600, 900, 2000 });

  ASSERT_TRUE(BoulderPillarBack(&PILLAR, { above }).empty());
}

/* as uneven as boulder dash's cave's are: its corners are 420 and 365 from its middle */
static const boulder_pillar UNEVEN_PILLAR = { { 9289, -2586, 109793 }, 420 };

static level_polygon uneven_pillar_front() {
  return triangle({ 8869, -2586, 109793 }, { 9021, -2586, 110041 }, { 8869, -2986, 109793 });
}

UTEST(boulder_walls, an_uneven_pillar_has_a_back) {
  ASSERT_EQ(1u, BoulderPillarBack(&UNEVEN_PILLAR, { uneven_pillar_front() }).size());
}

UTEST(boulder_walls, a_shafts_wall_facing_the_pillar_is_not_the_pillars) {
  const level_polygon shaft = triangle({ 1600, 500, 2000 }, { 1488, 500, 2352 }, { 1600, -200, 2000 });

  ASSERT_TRUE(BoulderPillarBack(&PILLAR, { shaft }).empty());
}

UTEST(boulder_walls, a_pillars_front_can_start_a_little_behind_its_middle) {
  const level_polygon front = triangle({ 1600, -200, 1970 }, { 1488, 500, 2352 }, { 1600, 500, 1970 });

  ASSERT_EQ(1u, BoulderPillarBack(&PILLAR, { front }).size());
}

/* its far lip is 100 to the right of its near one, and lower: from 400 down to 300 */
static const boulder_pit PIT = { { 1000, 0, 600 }, { 1000, 0, 600 }, { 3000, 100, 350 } };

static level_polygon near_floor() {
  return triangle({ 0, 600, 1000 }, { 800, 600, 1000 }, { 0, 600, 600 });
}

static level_polygon far_floor() {
  return triangle({ 100, 400, 3000 }, { 900, 300, 3000 }, { 100, 400, 3400 });
}

static level_polygon near_wall() {
  return triangle({ 0, 600, 1000 }, { 400, 600, 1000 }, { 400, 100, 1000 });
}

static level_polygons far_wall_in(const level_polygons &level) {
  return BoulderPitWalls(&PIT, {}, BoulderLevelOf(level)).far_wall;
}

static level_polygons far_wall() {
  return far_wall_in({ near_floor(), far_floor(), near_wall() });
}

UTEST(boulder_walls, a_pits_far_wall_hangs_from_its_far_lip) {
  const level_polygons wall = far_wall();

  ASSERT_EQ(1u, wall.size());
  ASSERT_EQ(100, wall[0].corners[0].x);
  ASSERT_EQ(400, wall[0].corners[0].y);
}

UTEST(boulder_walls, a_pits_far_wall_follows_its_far_lips_slope) {
  const level_polygons wall = far_wall();

  ASSERT_EQ(1u, wall.size());
  ASSERT_EQ(500, wall[0].corners[1].x);
  ASSERT_EQ(350, wall[0].corners[1].y);
}

UTEST(boulder_walls, a_pits_far_wall_is_as_deep_as_its_near_one) {
  const level_polygons wall = far_wall();

  ASSERT_EQ(1u, wall.size());
  ASSERT_EQ(500, wall[0].corners[1].y - wall[0].corners[2].y);
}

UTEST(boulder_walls, a_pits_far_walls_top_is_under_the_lips_ragged_edge) {
  const level_polygons wall = far_wall();

  ASSERT_EQ(1u, wall.size());
  ASSERT_EQ(3000 + BOULDER_LIP_OVERHANG, wall[0].corners[0].z);
}

UTEST(boulder_walls, a_pits_far_walls_foot_is_at_the_lip) {
  const level_polygons wall = far_wall();

  ASSERT_EQ(1u, wall.size());
  ASSERT_EQ(3000, wall[0].corners[2].z);
}

UTEST(boulder_walls, a_pits_far_wall_looks_like_its_near_one) {
  level_polygon painted = near_wall();
  level_polygons wall;

  painted.colors[0].b = 55;
  painted.texture_page = 66;
  wall = far_wall_in({ near_floor(), far_floor(), painted });
  ASSERT_EQ(1u, wall.size());
  ASSERT_EQ(55, wall[0].colors[0].b);
  ASSERT_EQ(66u, wall[0].texture_page);
}

/* another pit's near lip, 1000 to the right and sloping from 5000 to 4800, over a wall 700 deep */
static const boulder_pit PIT_COPYING_ANOTHER = { { -9000, 1000, 4900 }, { 1000, 0, 600 }, { 3000, 100, 350 } };

static level_polygons far_wall_copying_another() {
  const level_polygon others_floor = triangle({ 1000, 5000, -9000 }, { 1800, 4800, -9000 }, { 1000, 5000, -9400 });
  const level_polygon others_wall = triangle({ 1000, 5000, -9000 }, { 1400, 4900, -9000 }, { 1400, 4200, -9000 });
  const level_polygons level = { near_floor(), far_floor(), near_wall(), others_floor, others_wall };

  return BoulderPitWalls(&PIT_COPYING_ANOTHER, {}, BoulderLevelOf(level)).far_wall;
}

UTEST(boulder_walls, a_pit_can_copy_another_pits_wall) {
  const level_polygons wall = far_wall_copying_another();

  ASSERT_EQ(1u, wall.size());
  ASSERT_EQ(700, wall[0].corners[1].y - wall[0].corners[2].y);
}

UTEST(boulder_walls, a_wall_copied_from_a_sloping_lip_follows_the_far_lips_slope) {
  const level_polygons wall = far_wall_copying_another();

  ASSERT_EQ(1u, wall.size());
  ASSERT_EQ(500, wall[0].corners[1].x);
  ASSERT_EQ(350, wall[0].corners[1].y);
}

/* what isn't under the near lip, in a level with no wall that is */
static level_polygons far_wall_of_only(const level_polygon &polygon) {
  return far_wall_in({ near_floor(), far_floor(), polygon });
}

UTEST(boulder_walls, a_wall_right_of_the_path_is_not_the_pits) {
  ASSERT_TRUE(far_wall_of_only(triangle({ 2400, 600, 1000 }, { 2800, 600, 1000 }, { 2400, 100, 1000 })).empty());
}

UTEST(boulder_walls, a_wall_left_of_the_path_is_not_the_pits) {
  ASSERT_TRUE(far_wall_of_only(triangle({ -400, 600, 1000 }, { 0, 600, 1000 }, { 0, 100, 1000 })).empty());
}

UTEST(boulder_walls, a_wall_above_the_near_lip_is_not_the_pits) {
  ASSERT_TRUE(far_wall_of_only(triangle({ 0, 1200, 1000 }, { 400, 1200, 1000 }, { 0, 600, 1000 })).empty());
}

UTEST(boulder_walls, a_wall_a_little_above_the_near_lip_is_not_the_pits) {
  ASSERT_TRUE(far_wall_of_only(triangle({ 0, 650, 1000 }, { 400, 650, 1000 }, { 0, 600, 1000 })).empty());
}

UTEST(boulder_walls, a_ledge_high_over_the_near_lip_is_not_its_floor) {
  const level_polygon ledge = triangle({ 0, 1200, 1000 }, { 400, 1200, 1000 }, { 0, 1200, 600 });
  const level_polygons wall = far_wall_in({ near_floor(), far_floor(), near_wall(), ledge });

  ASSERT_EQ(1u, wall.size());
  ASSERT_EQ(400, wall[0].corners[0].y);
}

UTEST(boulder_walls, a_sides_upright_edge_at_the_lip_is_not_its_floor) {
  const level_polygon side = triangle({ 0, 600, 1000 }, { 0, 200, 1000 }, { 0, 600, 1400 });
  const level_polygons wall = far_wall_in({ near_floor(), far_floor(), near_wall(), side });

  ASSERT_EQ(1u, wall.size());
  ASSERT_EQ(400, wall[0].corners[0].y);
}

UTEST(boulder_walls, a_pits_side_wall_is_not_its_near_one) {
  ASSERT_TRUE(far_wall_of_only(triangle({ 0, 600, 1000 }, { 0, 600, 1400 }, { 0, 100, 1000 })).empty());
}

UTEST(boulder_walls, a_pit_without_its_far_lip_gets_no_wall) {
  ASSERT_TRUE(far_wall_in({ near_floor(), near_wall() }).empty());
}

UTEST(boulder_walls, a_pit_without_its_near_lip_gets_no_wall) {
  ASSERT_TRUE(far_wall_in({ far_floor(), near_wall() }).empty());
}

/* its near lip is really 10 over what the table says, and its far one 20 */
static const boulder_pit LONG_PIT = { { 0, 0, 600 }, { 0, 0, 600 }, { 4000, 0, 600 } };
/* it stands 200 lower than the lips do */
static const boulder_pillar LONG_PITS_PILLAR = { { 1200, 400, 2000 }, 600 };

/* the sides made for some walls in it, with a wall 500 deep under its near lip */
static level_polygons sides_by_pillar(const boulder_pillar &pillar, level_polygons walls) {
  walls.push_back(triangle({ 0, 610, 0 }, { 2400, 610, 0 }, { 0, 610, -400 }));
  walls.push_back(triangle({ 0, 620, 4000 }, { 2400, 620, 4000 }, { 0, 620, 4400 }));
  walls.push_back(triangle({ 0, 610, 0 }, { 400, 610, 0 }, { 400, 110, 0 }));
  return BoulderPitWalls(&LONG_PIT, { pillar }, BoulderLevelOf(walls)).sides;
}

static level_polygons sides_for(const level_polygons &walls) {
  return sides_by_pillar(LONG_PITS_PILLAR, walls);
}

/* a tile long, and 400 deep */
static level_polygon left_side_at(int32_t x, int32_t z, int32_t start_y, int32_t end_y) {
  return triangle({ x, start_y, z }, { x, start_y - 400, z }, { x, end_y, z + 400 });
}

static level_polygon right_side_at(int32_t x, int32_t z) {
  return triangle({ x, 300, z }, { x, 700, z }, { x, 700, z + 400 });
}

static level_polygon left_side() {
  return left_side_at(0, 1000, 700, 660);
}

UTEST(boulder_walls, a_pits_side_is_as_deep_as_its_near_wall) {
  const level_polygons sides = sides_for({ left_side() });

  ASSERT_EQ(1u, sides.size());
  ASSERT_EQ(500, sides[0].corners[1].y - sides[0].corners[2].y);
}

UTEST(boulder_walls, a_pits_side_starts_where_the_one_there_does) {
  const level_polygons sides = sides_for({ left_side() });

  ASSERT_EQ(1u, sides.size());
  ASSERT_EQ(700, sides[0].corners[0].y);
  ASSERT_EQ(1000, sides[0].corners[0].z);
}

UTEST(boulder_walls, a_pits_side_ends_where_the_one_there_does) {
  const level_polygons sides = sides_for({ left_side() });

  ASSERT_EQ(1u, sides.size());
  ASSERT_EQ(660, sides[0].corners[1].y);
  ASSERT_EQ(1400, sides[0].corners[1].z);
}

UTEST(boulder_walls, a_pits_left_side_is_just_left_of_the_one_there) {
  const level_polygons sides = sides_for({ left_side() });

  ASSERT_EQ(1u, sides.size());
  ASSERT_EQ(0 - BOULDER_SIDE_BEHIND, sides[0].corners[0].x);
}

UTEST(boulder_walls, a_pits_right_side_is_just_right_of_the_one_there) {
  const level_polygons sides = sides_for({ right_side_at(2400, 1000) });

  ASSERT_EQ(1u, sides.size());
  ASSERT_EQ(2400 + BOULDER_SIDE_BEHIND, sides[0].corners[0].x);
}

UTEST(boulder_walls, a_side_starts_at_its_highest_corner) {
  const level_polygons sides = sides_for({ right_side_at(2400, 1000) });

  ASSERT_EQ(1u, sides.size());
  ASSERT_EQ(700, sides[0].corners[0].y);
}

UTEST(boulder_walls, a_side_can_run_diagonally) {
  ASSERT_EQ(1u, sides_for({ triangle({ 0, 700, 1000 }, { 0, 300, 1000 }, { 400, 700, 1400 }) }).size());
}

UTEST(boulder_walls, a_side_can_be_where_the_path_bends_away) {
  ASSERT_EQ(1u, sides_for({ left_side_at(-1000, 1000, 700, 700) }).size());
}

UTEST(boulder_walls, a_side_facing_right_is_a_left_one_wherever_it_stands) {
  const level_polygons sides = sides_for({ left_side_at(1600, 700, 700, 700) });

  ASSERT_EQ(1u, sides.size());
  ASSERT_EQ(1600 - BOULDER_SIDE_BEHIND, sides[0].corners[0].x);
}

UTEST(boulder_walls, a_sides_biggest_polygon_says_which_way_it_faces) {
  const level_polygon small_facing_right = triangle({ 0, 510, 1000 }, { 0, 520, 1000 }, { 0, 520, 1400 });
  const level_polygons sides = sides_for({ small_facing_right, left_side() });

  ASSERT_EQ(1u, sides.size());
  ASSERT_EQ(0 - BOULDER_SIDE_BEHIND, sides[0].corners[0].x);
}

UTEST(boulder_walls, a_side_is_one_tile_of_a_wider_near_wall) {
  const level_polygon second_tile = triangle({ 400, 610, 0 }, { 800, 610, 0 }, { 800, 110, 0 });

  ASSERT_EQ(1u, sides_for({ left_side(), second_tile }).size());
}

UTEST(boulder_walls, a_side_of_many_polygons_gets_one_from_its_highest) {
  const level_polygon under = triangle({ 0, 500, 1000 }, { 0, 460, 1400 }, { 0, 480, 1400 });
  const level_polygons sides = sides_for({ under, left_side() });

  ASSERT_EQ(1u, sides.size());
  ASSERT_EQ(700, sides[0].corners[0].y);
}

UTEST(boulder_walls, a_side_in_two_parts_gets_one_from_the_upper) {
  const level_polygon lower_part = left_side_at(0, 1008, 500, 500);
  const level_polygons sides = sides_for({ left_side(), lower_part });

  ASSERT_EQ(1u, sides.size());
  ASSERT_EQ(700, sides[0].corners[0].y);
}

UTEST(boulder_walls, a_lower_side_that_ends_sooner_gets_its_own) {
  const level_polygon shorter = triangle({ 0, 500, 1000 }, { 0, 100, 1000 }, { 0, 500, 1200 });

  ASSERT_EQ(2u, sides_for({ left_side(), shorter }).size());
}

UTEST(boulder_walls, a_side_under_a_high_wall_hangs_from_the_paths_height) {
  const level_polygon high_wall = triangle({ 0, 3000, 0 }, { 0, 100, 0 }, { 0, 3000, 400 });
  const level_polygons sides = sides_for({ high_wall });

  ASSERT_EQ(1u, sides.size());
  ASSERT_EQ(600, sides[0].corners[0].y);
}

UTEST(boulder_walls, a_wall_above_the_path_is_not_a_side) {
  ASSERT_TRUE(sides_for({ left_side_at(0, 100, 1100, 1100) }).empty());
}

UTEST(boulder_walls, a_wall_above_the_path_by_a_low_pillar_is_not_a_side) {
  ASSERT_TRUE(sides_for({ left_side_at(0, 1800, 900, 900) }).empty());
}

UTEST(boulder_walls, a_wall_far_from_the_lips_is_a_side_by_a_pillar_that_way) {
  const boulder_pillar far_right = { { 4200, 400, 2000 }, 600 };

  ASSERT_EQ(1u, sides_by_pillar(far_right, { right_side_at(5400, 1800) }).size());
}

UTEST(boulder_walls, a_wall_before_the_pit_is_not_a_side) {
  ASSERT_TRUE(sides_for({ left_side_at(0, -400, 700, 700) }).empty());
}

UTEST(boulder_walls, a_wall_past_the_pit_is_not_a_side) {
  ASSERT_TRUE(sides_for({ left_side_at(0, 4000, 700, 700) }).empty());
}

UTEST(boulder_walls, a_wall_far_from_the_path_is_not_a_side) {
  ASSERT_TRUE(sides_for({ left_side_at(-2000, 1000, 700, 700) }).empty());
}

UTEST(boulder_walls, a_wall_across_the_path_is_not_a_side) {
  ASSERT_TRUE(sides_for({ triangle({ 0, 700, 1000 }, { 0, 300, 1000 }, { 900, 700, 1400 }) }).empty());
}

UTEST(boulder_walls, a_slope_is_not_a_side) {
  ASSERT_TRUE(sides_for({ triangle({ 0, 700, 1000 }, { 200, 300, 1200 }, { 0, 700, 1400 }) }).empty());
}

UTEST(boulder_walls, a_pillars_wall_is_not_a_side) {
  ASSERT_TRUE(sides_for({ triangle({ 1800, 400, 2000 }, { 1688, 400, 2352 }, { 1800, -200, 2000 }) }).empty());
}

UTEST(boulder_walls, a_half_pillar_against_the_near_wall_is_not_a_side) {
  ASSERT_TRUE(sides_for({ triangle({ 1800, 600, 0 }, { 1688, 600, 352 }, { 1800, -200, 0 }) }).empty());
}

UTEST(boulder_walls, a_side_across_a_step_starts_where_the_one_before_ends) {
  const level_polygons sides = sides_for({ left_side(), left_side_at(400, 1800, 500, 500) });

  ASSERT_EQ(3u, sides.size());
  ASSERT_EQ(0 - BOULDER_SIDE_BEHIND, sides[2].corners[0].x);
  ASSERT_EQ(660, sides[2].corners[0].y);
  ASSERT_EQ(1400, sides[2].corners[0].z);
}

UTEST(boulder_walls, a_side_across_a_step_ends_where_the_next_starts) {
  const level_polygons sides = sides_for({ left_side(), left_side_at(400, 1800, 500, 500) });

  ASSERT_EQ(3u, sides.size());
  ASSERT_EQ(400 - BOULDER_SIDE_BEHIND, sides[2].corners[1].x);
  ASSERT_EQ(500, sides[2].corners[1].y);
  ASSERT_EQ(1800, sides[2].corners[1].z);
}

UTEST(boulder_walls, a_step_straight_across_gets_a_side) {
  ASSERT_EQ(3u, sides_for({ left_side(), left_side_at(400, 1400, 600, 600) }).size());
}

UTEST(boulder_walls, a_step_goes_to_the_nearest_side) {
  const level_polygons sides = sides_for({
    left_side(), left_side_at(400, 1800, 500, 500), left_side_at(400, 1600, 500, 500) });

  ASSERT_EQ(4u, sides.size());
  ASSERT_EQ(1600, sides[3].corners[1].z);
}

UTEST(boulder_walls, a_gap_longer_than_a_tile_gets_no_side) {
  ASSERT_EQ(2u, sides_for({ left_side(), left_side_at(0, 1920, 500, 500) }).size());
}

UTEST(boulder_walls, a_step_wider_than_a_tile_gets_no_side) {
  ASSERT_EQ(2u, sides_for({ left_side(), left_side_at(520, 1800, 500, 500) }).size());
}

UTEST(boulder_walls, a_drop_steeper_than_the_paths_gets_no_side) {
  ASSERT_EQ(2u, sides_for({ left_side_at(0, 1000, 800, 800), left_side_at(0, 1800, -50, -50) }).size());
}

UTEST(boulder_walls, a_left_side_is_not_joined_to_a_right_one) {
  ASSERT_EQ(2u, sides_for({ left_side(), right_side_at(400, 1800) }).size());
}

UTEST(boulder_walls, sides_overlapping_a_little_have_no_gap_between_them) {
  ASSERT_EQ(3u, sides_for({ left_side(), left_side_at(0, 1368, 600, 600), left_side_at(0, 1768, 600, 600) }).size());
}

UTEST(boulder_walls, a_pits_near_lip_is_joined_to_its_first_side) {
  const level_polygons sides = sides_for({ left_side_at(400, 400, 700, 700) });

  ASSERT_EQ(2u, sides.size());
  ASSERT_EQ(0 - BOULDER_SIDE_BEHIND, sides[1].corners[0].x);
  ASSERT_EQ(610, sides[1].corners[0].y);
  ASSERT_EQ(0, sides[1].corners[0].z);
}

UTEST(boulder_walls, a_pits_last_left_side_is_joined_to_its_far_lips_left_end) {
  const level_polygons sides = sides_for({ left_side_at(0, 3200, 700, 700) });

  ASSERT_EQ(2u, sides.size());
  ASSERT_EQ(0 - BOULDER_SIDE_BEHIND, sides[1].corners[1].x);
  ASSERT_EQ(620, sides[1].corners[1].y);
  ASSERT_EQ(4000, sides[1].corners[1].z);
}

UTEST(boulder_walls, a_pits_last_right_side_is_joined_to_its_far_lips_right_end) {
  const level_polygons sides = sides_for({ right_side_at(2400, 3200) });

  ASSERT_EQ(2u, sides.size());
  ASSERT_EQ(2400 + BOULDER_SIDE_BEHIND, sides[1].corners[1].x);
}
