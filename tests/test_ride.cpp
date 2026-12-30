#include <string.h>
#include "utest.h"
#include "pc/ride.h"

#define ORIGIN 128 /* a frame offset that puts a vertex's own position at its spot */

static uint32_t in_words[RIDE_FRAME_WORDS], out_words[RIDE_FRAME_WORDS];
static svtx_frame *in = reinterpret_cast<svtx_frame*>(in_words);
static svtx_frame *out = reinterpret_cast<svtx_frame*>(out_words);
static tgeo_polygon polys[4];

static void Frame(int vertex_count) {
  memset(in_words, 0, sizeof(in_words));
  memset(out_words, 0, sizeof(out_words));
  in->length = vertex_count;
  in->x = ORIGIN;
  in->y = ORIGIN;
  in->z = ORIGIN;
}

static void Vertex(int idx, int x, int y, int z) {
  in->vertices[idx].x = x;
  in->vertices[idx].y = y;
  in->vertices[idx].z = z;
}

static void Polygon(int idx, int a, int b, int c) {
  polys[idx].a_idx = a * sizeof(svtx_vertex);
  polys[idx].b_idx = b * sizeof(svtx_vertex);
  polys[idx].c_idx = c * sizeof(svtx_vertex);
}

static int SameSpot(svtx_vertex *a, svtx_vertex *b) {
  return a->x == b->x && a->y == b->y && a->z == b->z;
}

/* a hog of one triangle, at the ground, under a rider of one triangle */
static void HogUnderRider() {
  Frame(6);
  Vertex(0, 100, 0, 90);
  Vertex(1, 140, 30, 120);
  Vertex(2, 120, 40, 160);
  Vertex(3, 110, 50, 100);
  Vertex(4, 130, 80, 110);
  Vertex(5, 125, 70, 130);
  Polygon(0, 3, 4, 5);
  Polygon(1, 0, 1, 2);
}

UTEST(ride, the_hog_folds_away_to_a_point) {
  HogUnderRider();
  ASSERT_TRUE(RideRiderFrame(in, in, polys, 2, RIDE_SEATED, out));
  ASSERT_TRUE(SameSpot(&out->vertices[0], &out->vertices[1]));
  ASSERT_TRUE(SameSpot(&out->vertices[0], &out->vertices[2]));
}

UTEST(ride, the_rider_keeps_his_shape) {
  HogUnderRider();
  RideRiderFrame(in, in, polys, 2, RIDE_SEATED, out);
  ASSERT_TRUE(SameSpot(&in->vertices[3], &out->vertices[3]));
  ASSERT_TRUE(SameSpot(&in->vertices[4], &out->vertices[4]));
  ASSERT_TRUE(SameSpot(&in->vertices[5], &out->vertices[5]));
}

UTEST(ride, the_hog_alone_has_its_rider_folded_away_to_a_point) {
  HogUnderRider();
  ASSERT_TRUE(RideHogFrame(in, in, polys, 2, out));
  ASSERT_TRUE(SameSpot(&out->vertices[3], &out->vertices[4]));
  ASSERT_TRUE(SameSpot(&out->vertices[3], &out->vertices[5]));
}

UTEST(ride, the_hog_alone_keeps_its_shape) {
  HogUnderRider();
  RideHogFrame(in, in, polys, 2, out);
  ASSERT_TRUE(SameSpot(&in->vertices[0], &out->vertices[0]));
  ASSERT_TRUE(SameSpot(&in->vertices[1], &out->vertices[1]));
  ASSERT_TRUE(SameSpot(&in->vertices[2], &out->vertices[2]));
}

UTEST(ride, the_hog_alone_stays_on_the_ground) {
  HogUnderRider();
  RideHogFrame(in, in, polys, 2, out);
  ASSERT_EQ(in->y, out->y);
}

UTEST(ride, the_rider_sits_up_on_the_mounts_shoulders) {
  HogUnderRider();
  RideRiderFrame(in, in, polys, 2, RIDE_SEATED, out);
  ASSERT_EQ(in->x, out->x);
  ASSERT_EQ(in->y + RIDE_SEAT_Y, out->y);
  ASSERT_EQ(in->z + RIDE_SEAT_Z, out->z);
}

UTEST(ride, with_no_seat_share_he_stands_on_the_ground) {
  HogUnderRider();
  RideRiderFrame(in, in, polys, 2, 0, out);
  ASSERT_EQ(in->y, out->y);
  ASSERT_EQ(in->z, out->z);
}

UTEST(ride, with_half_the_seat_share_he_is_halfway_up) {
  HogUnderRider();
  RideRiderFrame(in, in, polys, 2, RIDE_SEATED / 2, out);
  ASSERT_EQ(in->y + RIDE_SEAT_Y / 2, out->y);
  ASSERT_EQ(in->z + RIDE_SEAT_Z / 2, out->z);
}

UTEST(ride, a_vertex_no_polygon_uses_is_no_part_of_the_hog) {
  HogUnderRider();
  in->length = 7;
  Vertex(6, 100, 0, 80);
  in->vertices[0].y = 1;
  RideRiderFrame(in, in, polys, 2, RIDE_SEATED, out);
  ASSERT_TRUE(SameSpot(&out->vertices[0], &out->vertices[1]));
  ASSERT_TRUE(SameSpot(&out->vertices[0], &out->vertices[2]));
}

UTEST(ride, the_hog_folds_away_while_he_dips_below_it) {
  static uint32_t first_words[RIDE_FRAME_WORDS];
  svtx_frame *first = reinterpret_cast<svtx_frame*>(first_words);

  HogUnderRider();
  memcpy(first_words, in_words, sizeof(first_words));
  in->vertices[3].y = 0;
  in->vertices[0].y = 10;
  RideRiderFrame(in, first, polys, 2, RIDE_SEATED, out);
  ASSERT_TRUE(SameSpot(&out->vertices[0], &out->vertices[1]));
  ASSERT_TRUE(SameSpot(&out->vertices[0], &out->vertices[2]));
  ASSERT_TRUE(SameSpot(&in->vertices[3], &out->vertices[3]));
}

UTEST(ride, a_model_too_big_to_copy_has_no_rider) {
  HogUnderRider();
  in->length = RIDE_MAX_VERTICES + 1;
  ASSERT_FALSE(RideRiderFrame(in, in, polys, 2, RIDE_SEATED, out));
}

UTEST(ride, a_model_too_big_to_copy_has_no_hog_alone) {
  HogUnderRider();
  in->length = RIDE_MAX_VERTICES + 1;
  ASSERT_FALSE(RideHogFrame(in, in, polys, 2, out));
}

#define HOG_FRAMES 11
#define RUN_FRAMES 10

UTEST(ride, the_run_starts_with_the_hogs_animation) {
  ASSERT_EQ(0, RideRunFrame(0, HOG_FRAMES, RUN_FRAMES));
}

UTEST(ride, the_run_is_as_far_through_as_the_hogs_animation) {
  ASSERT_EQ(5, RideRunFrame(6, HOG_FRAMES, RUN_FRAMES));
}

UTEST(ride, the_run_ends_with_the_hogs_animation) {
  ASSERT_EQ(RUN_FRAMES - 1, RideRunFrame(HOG_FRAMES - 1, HOG_FRAMES, RUN_FRAMES));
}

#define CLIMB_FRAMES 12

UTEST(ride, he_has_no_seat_while_standing_by) {
  ASSERT_EQ(0, RideSeatShare(RIDE_STANDING_BY, 5, CLIMB_FRAMES));
}

UTEST(ride, he_starts_climbing_on_from_the_ground) {
  ASSERT_EQ(0, RideSeatShare(RIDE_CLIMBING_ON, 0, CLIMB_FRAMES));
}

UTEST(ride, he_rises_as_he_climbs_on) {
  ASSERT_GT(RideSeatShare(RIDE_CLIMBING_ON, 6, CLIMB_FRAMES), RideSeatShare(RIDE_CLIMBING_ON, 3, CLIMB_FRAMES));
  ASSERT_LT(RideSeatShare(RIDE_CLIMBING_ON, 6, CLIMB_FRAMES), RIDE_SEATED);
}

UTEST(ride, he_is_seated_by_the_end_of_climbing_on) {
  ASSERT_EQ(RIDE_SEATED, RideSeatShare(RIDE_CLIMBING_ON, CLIMB_FRAMES - 1, CLIMB_FRAMES));
}

UTEST(ride, he_is_seated_while_riding) {
  ASSERT_EQ(RIDE_SEATED, RideSeatShare(RIDE_RIDING, 0, CLIMB_FRAMES));
}

#define QUARTER_TURN 0x400
#define IN_FRONT 0

/* offsets of 0 put a vertex's own position 128 below its byte */
static void InFront() {
  Frame(1);
  in->x = in->y = in->z = 0;
  Vertex(IN_FRONT, 128, 128 + 30, 128 + 40);
}

static int TurnedX(int idx) { return out->x - 128 + out->vertices[idx].x; }
static int TurnedY(int idx) { return out->y - 128 + out->vertices[idx].y; }
static int TurnedZ(int idx) { return out->z - 128 + out->vertices[idx].z; }

UTEST(ride, a_quarter_turn_takes_what_is_in_front_to_the_side) {
  InFront();
  ASSERT_TRUE(RideTurn(in, QUARTER_TURN, out));
  ASSERT_EQ(40, TurnedX(IN_FRONT));
  ASSERT_EQ(0, TurnedZ(IN_FRONT));
}

UTEST(ride, a_half_turn_takes_what_is_in_front_behind) {
  InFront();
  RideTurn(in, 2 * QUARTER_TURN, out);
  ASSERT_EQ(0, TurnedX(IN_FRONT));
  ASSERT_EQ(-40, TurnedZ(IN_FRONT));
}

UTEST(ride, turning_keeps_heights) {
  InFront();
  RideTurn(in, QUARTER_TURN, out);
  ASSERT_EQ(30, TurnedY(IN_FRONT));
}

UTEST(ride, a_model_too_big_to_copy_isnt_turned) {
  InFront();
  in->length = RIDE_MAX_VERTICES + 1;
  ASSERT_FALSE(RideTurn(in, QUARTER_TURN, out));
}

#define ABOVE_THE_HOG 40000

UTEST(ride, a_rider_is_lifted_from_the_hogs_back_to_the_top_of_what_carries_him) {
  ASSERT_EQ(ABOVE_THE_HOG, RideLiftY(RIDE_HOG_BACK_Y + ABOVE_THE_HOG, RIDE_SEATED));
}

UTEST(ride, a_rider_is_lowered_onto_a_mount_shorter_than_the_hog) {
  ASSERT_EQ(-RIDE_HOG_BACK_Y / 2, RideLiftY(RIDE_HOG_BACK_Y / 2, RIDE_SEATED));
}

UTEST(ride, a_rider_half_way_on_is_lifted_half_the_way) {
  ASSERT_EQ(ABOVE_THE_HOG / 2, RideLiftY(RIDE_HOG_BACK_Y + ABOVE_THE_HOG, RIDE_SEATED / 2));
}

UTEST(ride, a_rider_is_lifted_onto_a_mount_many_times_the_hogs_height) {
  ASSERT_EQ(RIDE_HOG_BACK_Y * 19, RideLiftY(RIDE_HOG_BACK_Y * 20, RIDE_SEATED));
}

UTEST(ride, crash_sits_towards_the_back_of_another_model) {
  ASSERT_EQ(RIDE_MODEL_SEAT_Z, RideModelSeatZ(RIDE_SEATED));
}

UTEST(ride, crash_half_way_onto_another_model_is_half_way_back) {
  ASSERT_EQ(RIDE_MODEL_SEAT_Z / 2, RideModelSeatZ(RIDE_SEATED / 2));
}

UTEST(ride, hog_wild_is_a_hog_level) {
  ASSERT_TRUE(RideIsHogLevel(LID_HOGWILD));
}

UTEST(ride, whole_hog_is_a_hog_level) {
  ASSERT_TRUE(RideIsHogLevel(LID_WHOLEHOG));
}

UTEST(ride, boulders_isnt_a_hog_level) {
  ASSERT_FALSE(RideIsHogLevel(LID_BOULDERS));
}

#define BACK_Y 40
#define HEAD_Y 60

/* a hog whose head is higher than its back, under a rider higher still */
static void HogWithHead() {
  Frame(7);
  Vertex(0, 0, 0, 0);
  Vertex(1, 10, BACK_Y, 0);
  Vertex(2, 0, HEAD_Y, 60);
  Vertex(3, 0, 80, 0);
  Vertex(4, 5, 90, 0);
  Vertex(5, 0, 90, 5);
  Polygon(0, 0, 1, 2);
  Polygon(1, 3, 4, 5);
}

UTEST(ride, the_hogs_back_is_its_highest_point_behind_its_head) {
  HogWithHead();
  ASSERT_EQ(BACK_Y, RideHogBackY(in, in, polys, 2));
}

UTEST(ride, the_hogs_back_rises_with_its_frame) {
  HogWithHead();
  in->y += 7;
  ASSERT_EQ(BACK_Y + 7, RideHogBackY(in, in, polys, 2));
}

UTEST(ride, a_rider_as_tall_as_crash_keeps_its_size) {
  ASSERT_EQ(0x1000, RideRiderScale(0x1000, RIDE_RIDER_HEIGHT_Y));
}

UTEST(ride, a_rider_twice_as_tall_as_crash_is_halved) {
  ASSERT_EQ(0x800, RideRiderScale(0x1000, RIDE_RIDER_HEIGHT_Y * 2));
}

UTEST(ride, a_small_rider_isnt_enlarged) {
  ASSERT_EQ(0x1000, RideRiderScale(0x1000, RIDE_RIDER_HEIGHT_Y / 2));
}
