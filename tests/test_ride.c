#include <string.h>
#include "utest.h"
#include "pc/ride.h"

#define ORIGIN 128 /* a frame offset that puts a vertex's own position at its spot */

static uint32_t in_words[RIDE_FRAME_WORDS], out_words[RIDE_FRAME_WORDS];
static svtx_frame *in = (svtx_frame*)in_words;
static svtx_frame *out = (svtx_frame*)out_words;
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
  ASSERT_TRUE(RideRiderFrame(in, polys, 2, out));
  ASSERT_TRUE(SameSpot(&out->vertices[0], &out->vertices[1]));
  ASSERT_TRUE(SameSpot(&out->vertices[0], &out->vertices[2]));
}

UTEST(ride, the_rider_keeps_his_shape) {
  HogUnderRider();
  RideRiderFrame(in, polys, 2, out);
  ASSERT_TRUE(SameSpot(&in->vertices[3], &out->vertices[3]));
  ASSERT_TRUE(SameSpot(&in->vertices[4], &out->vertices[4]));
  ASSERT_TRUE(SameSpot(&in->vertices[5], &out->vertices[5]));
}

UTEST(ride, the_rider_sits_up_on_the_mounts_shoulders) {
  HogUnderRider();
  RideRiderFrame(in, polys, 2, out);
  ASSERT_EQ(in->x, out->x);
  ASSERT_EQ(in->y + RIDE_SEAT_Y, out->y);
  ASSERT_EQ(in->z + RIDE_SEAT_Z, out->z);
}

UTEST(ride, a_model_too_big_to_copy_has_no_rider) {
  HogUnderRider();
  in->length = RIDE_MAX_VERTICES + 1;
  ASSERT_FALSE(RideRiderFrame(in, polys, 2, out));
}
