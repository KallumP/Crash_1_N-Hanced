#include "utest.h"
#include "pc/levelworlds.h"

#define NEAR_ZONE 1
#define FAR_ZONE 0

static level_world terrain(eid_t name, uint32_t polygon_count) {
  level_world world = { 0 };

  world.name = name;
  world.polygon_count = polygon_count;
  return world;
}

static level_world backdrop(eid_t name) {
  level_world world = terrain(name, 10);

  world.is_backdrop = 1;
  return world;
}

/* worlds 1 to count, of that many polygons each */
static level_worlds level_of(int count, uint32_t polygon_count) {
  level_worlds level = { 0 };
  level_world world;
  int i;

  for (i=1;i<=count;i++) {
    world = terrain(i, polygon_count);
    LevelWorldsAdd(&level, &world);
  }
  return level;
}

UTEST(levelworlds, a_world_two_zones_share_is_in_the_level_once) {
  const level_world shared = terrain(1, 10);
  level_worlds level = { 0 };

  LevelWorldsAdd(&level, &shared);
  LevelWorldsAdd(&level, &shared);
  ASSERT_EQ(1, level.count);
}

UTEST(levelworlds, a_level_with_as_many_worlds_as_there_is_room_for_has_none_left_out) {
  ASSERT_FALSE(level_of(LEVEL_AHEAD_NAMES_MAX, 10).some_left_out);
}

UTEST(levelworlds, a_level_with_a_world_too_many_has_some_left_out) {
  ASSERT_TRUE(level_of(LEVEL_AHEAD_NAMES_MAX + 1, 10).some_left_out);
}

UTEST(levelworlds, a_world_shared_in_a_full_level_isnt_left_out) {
  level_worlds level = level_of(LEVEL_AHEAD_NAMES_MAX, 10);
  const level_world shared = terrain(1, 10);

  LevelWorldsAdd(&level, &shared);
  ASSERT_FALSE(level.some_left_out);
}

UTEST(levelworlds, terrain_far_off_is_shown) {
  const level_world world = terrain(1, 10);

  ASSERT_TRUE(LevelWorldIsShown(&world, FAR_ZONE));
}

UTEST(levelworlds, a_backdrop_of_a_near_zone_is_shown) {
  const level_world world = backdrop(1);

  ASSERT_TRUE(LevelWorldIsShown(&world, NEAR_ZONE));
}

UTEST(levelworlds, a_backdrop_of_a_zone_far_off_isnt_shown) {
  const level_world world = backdrop(1);

  ASSERT_FALSE(LevelWorldIsShown(&world, FAR_ZONE));
}

static int every_world_in_view(const level_world *world) {
  return 1;
}

static int all_but_the_first_in_view(const level_world *world) {
  return world->name != 1;
}

static const level_ahead_list no_worlds = { { 0 }, 0 };
static const level_ahead_list the_second = { { 2 }, 1 };
static const level_worlds_here nothing_here = { no_worlds, 0, no_worlds };

static level_worlds_chosen chosen_from(level_worlds level, uint32_t own_polygons, const level_ahead_list *near) {
  const level_worlds_here here = { no_worlds, own_polygons, *near };
  level_worlds_chosen chosen;

  LevelWorldsChoose(&level, &here, every_world_in_view, &chosen);
  return chosen;
}

UTEST(levelworlds, every_world_of_a_level_is_chosen) {
  ASSERT_EQ(3, chosen_from(level_of(3, 10), 0, &no_worlds).names.count);
}

UTEST(levelworlds, the_eyes_own_zones_worlds_arent_chosen_again) {
  const level_worlds_here here = { the_second, 10, no_worlds };
  const level_worlds level = level_of(2, 10);
  level_worlds_chosen chosen;

  LevelWorldsChoose(&level, &here, every_world_in_view, &chosen);
  ASSERT_EQ(1, chosen.names.count);
  ASSERT_EQ(1u, chosen.names.names[0]);
}

UTEST(levelworlds, a_near_zones_world_is_chosen_before_a_far_ones) {
  ASSERT_EQ(2u, chosen_from(level_of(2, 10), 0, &the_second).names.names[0]);
}

UTEST(levelworlds, a_world_out_of_view_isnt_chosen) {
  const level_worlds level = level_of(2, 10);
  level_worlds_chosen chosen;

  LevelWorldsChoose(&level, &nothing_here, all_but_the_first_in_view, &chosen);
  ASSERT_EQ(1, chosen.names.count);
  ASSERT_EQ(2u, chosen.names.names[0]);
}

UTEST(levelworlds, a_world_out_of_view_isnt_counted_as_left_out) {
  const level_worlds level = level_of(2, 10);
  level_worlds_chosen chosen;

  LevelWorldsChoose(&level, &nothing_here, all_but_the_first_in_view, &chosen);
  ASSERT_FALSE(chosen.some_left_out);
}

UTEST(levelworlds, the_eyes_own_zones_polygons_count_towards_the_total) {
  ASSERT_EQ(25u, chosen_from(level_of(2, 10), 5, &no_worlds).total_polygons);
}

UTEST(levelworlds, worlds_with_the_most_polygons_there_is_room_for_are_chosen) {
  ASSERT_EQ(1, chosen_from(level_of(1, 100), LEVEL_WORLDS_POLYGONS_MAX - 100, &no_worlds).names.count);
}

UTEST(levelworlds, a_world_a_polygon_too_big_isnt_chosen) {
  ASSERT_EQ(0, chosen_from(level_of(1, 101), LEVEL_WORLDS_POLYGONS_MAX - 100, &no_worlds).names.count);
}

UTEST(levelworlds, a_world_too_big_is_counted_as_left_out) {
  ASSERT_TRUE(chosen_from(level_of(1, 101), LEVEL_WORLDS_POLYGONS_MAX - 100, &no_worlds).some_left_out);
}

UTEST(levelworlds, a_smaller_world_after_one_too_big_is_chosen) {
  const level_world smaller = terrain(2, 50);
  level_worlds level = level_of(1, 101);
  level_worlds_chosen chosen;

  LevelWorldsAdd(&level, &smaller);
  chosen = chosen_from(level, LEVEL_WORLDS_POLYGONS_MAX - 100, &no_worlds);
  ASSERT_EQ(1, chosen.names.count);
  ASSERT_EQ(2u, chosen.names.names[0]);
}

UTEST(levelworlds, a_level_with_worlds_left_out_has_them_left_out_of_whats_chosen) {
  ASSERT_TRUE(chosen_from(level_of(LEVEL_AHEAD_NAMES_MAX + 1, 10), 0, &no_worlds).some_left_out);
}

#define IN_FOG 1
#define NOT_IN_FOG 0

static const rgb8 white = { { 255, 255, 255 } };
static const rgb8 black = { { 0, 0, 0 } };

UTEST(levelworlds, in_mist_the_level_is_drawn_as_deep_as_the_mist_is_complete) {
  ASSERT_EQ(10000, LevelWorldsDepthMax(IN_FOG, &white, 10000));
}

UTEST(levelworlds, in_mist_complete_past_the_deepest_an_object_can_be_the_level_stops_there) {
  ASSERT_EQ(LEVEL_WORLDS_DEPTH_MAX, LevelWorldsDepthMax(IN_FOG, &white, LEVEL_WORLDS_DEPTH_MAX + 1));
}

UTEST(levelworlds, in_fog_to_black_the_level_is_drawn_to_its_full_depth) {
  ASSERT_EQ(LEVEL_WORLDS_DEPTH_MAX, LevelWorldsDepthMax(IN_FOG, &black, 10000));
}

UTEST(levelworlds, out_of_fog_the_level_is_drawn_to_its_full_depth) {
  ASSERT_EQ(LEVEL_WORLDS_DEPTH_MAX, LevelWorldsDepthMax(NOT_IN_FOG, &white, 10000));
}

UTEST(levelworlds, a_world_as_deep_as_is_drawn_is_near_enough) {
  ASSERT_TRUE(LevelWorldIsNearEnough(10000, 0, 10000));
}

UTEST(levelworlds, a_world_past_the_depth_drawn_is_too_far) {
  ASSERT_FALSE(LevelWorldIsNearEnough(10001, 0, 10000));
}

UTEST(levelworlds, a_world_reaching_back_to_the_depth_drawn_is_near_enough) {
  ASSERT_TRUE(LevelWorldIsNearEnough(10500, 500, 10000));
}

static vec at(int32_t x, int32_t y, int32_t z) {
  vec v;

  v.x = x; v.y = y; v.z = z;
  return v;
}

UTEST(levelworlds, a_box_takes_in_a_point_below_it) {
  const vec point = at(-5, 0, 0);
  level_box box = { at(0, 0, 0), at(10, 10, 10) };

  LevelBoxTakeIn(&box, &point);
  ASSERT_EQ(-5, box.low.x);
}

UTEST(levelworlds, a_box_takes_in_a_point_above_it) {
  const vec point = at(0, 0, 15);
  level_box box = { at(0, 0, 0), at(10, 10, 10) };

  LevelBoxTakeIn(&box, &point);
  ASSERT_EQ(15, box.high.z);
}

UTEST(levelworlds, a_boxs_radius_reaches_its_corners) {
  const level_box box = { at(-2, -3, -6), at(2, 3, 6) };

  ASSERT_EQ(7, LevelBoxRadius(&box));
}

UTEST(levelworlds, a_pass_draws_as_many_worlds_as_a_zone_has_room_for) {
  ASSERT_EQ(LEVEL_WORLDS_PASS_MAX, LevelWorldsPassSize(19, 1));
}

UTEST(levelworlds, the_last_pass_draws_the_worlds_that_are_left) {
  ASSERT_EQ(3, LevelWorldsPassSize(19, 2));
}

UTEST(levelworlds, worlds_left_after_full_passes_take_another) {
  ASSERT_EQ(3, LevelWorldsPassCount(19));
}

UTEST(levelworlds, worlds_filling_their_passes_take_no_more) {
  ASSERT_EQ(2, LevelWorldsPassCount(16));
}

UTEST(levelworlds, no_worlds_take_no_pass) {
  ASSERT_EQ(0, LevelWorldsPassCount(0));
}
