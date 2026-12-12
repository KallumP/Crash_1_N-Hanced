#include "utest.h"
#include "pc/mapfollow.h"

static vec Spot(int32_t x) {
  vec spot = { .x = x, .y = 0, .z = 0 };
  return spot;
}

UTEST(mapfollow, a_trail_keeps_each_spot_player_one_moves_to) {
  map_trail trail;
  vec start = Spot(0), along = Spot(0x1000);
  ang facing = { 0 };

  MapTrailReset(&trail);
  MapTrailRecord(&trail, &start, &facing);
  MapTrailRecord(&trail, &along, &facing);
  ASSERT_EQ(2, trail.count);
}

UTEST(mapfollow, a_trail_keeps_no_spot_while_player_one_stands) {
  map_trail trail;
  vec start = Spot(0);
  ang facing = { 0 };

  MapTrailReset(&trail);
  MapTrailRecord(&trail, &start, &facing);
  MapTrailRecord(&trail, &start, &facing);
  ASSERT_EQ(1, trail.count);
}
