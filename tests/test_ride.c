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
  ASSERT_TRUE(RideRiderFrame(in, in, polys, 2, out));
  ASSERT_TRUE(SameSpot(&out->vertices[0], &out->vertices[1]));
  ASSERT_TRUE(SameSpot(&out->vertices[0], &out->vertices[2]));
}

UTEST(ride, the_rider_keeps_his_shape) {
  HogUnderRider();
  RideRiderFrame(in, in, polys, 2, out);
  ASSERT_TRUE(SameSpot(&in->vertices[3], &out->vertices[3]));
  ASSERT_TRUE(SameSpot(&in->vertices[4], &out->vertices[4]));
  ASSERT_TRUE(SameSpot(&in->vertices[5], &out->vertices[5]));
}

UTEST(ride, the_rider_sits_up_on_the_mounts_shoulders) {
  HogUnderRider();
  RideRiderFrame(in, in, polys, 2, out);
  ASSERT_EQ(in->x, out->x);
  ASSERT_EQ(in->y + RIDE_SEAT_Y, out->y);
  ASSERT_EQ(in->z + RIDE_SEAT_Z, out->z);
}

UTEST(ride, a_vertex_no_polygon_uses_is_no_part_of_the_hog) {
  HogUnderRider();
  in->length = 7;
  Vertex(6, 100, 0, 80);
  in->vertices[0].y = 1;
  RideRiderFrame(in, in, polys, 2, out);
  ASSERT_TRUE(SameSpot(&out->vertices[0], &out->vertices[1]));
  ASSERT_TRUE(SameSpot(&out->vertices[0], &out->vertices[2]));
}

UTEST(ride, the_hog_folds_away_while_he_dips_below_it) {
  static uint32_t first_words[RIDE_FRAME_WORDS];
  svtx_frame *first = (svtx_frame*)first_words;

  HogUnderRider();
  memcpy(first_words, in_words, sizeof(first_words));
  in->vertices[3].y = 0;
  in->vertices[0].y = 10;
  RideRiderFrame(in, first, polys, 2, out);
  ASSERT_TRUE(SameSpot(&out->vertices[0], &out->vertices[1]));
  ASSERT_TRUE(SameSpot(&out->vertices[0], &out->vertices[2]));
  ASSERT_TRUE(SameSpot(&in->vertices[3], &out->vertices[3]));
}

UTEST(ride, a_model_too_big_to_copy_has_no_rider) {
  HogUnderRider();
  in->length = RIDE_MAX_VERTICES + 1;
  ASSERT_FALSE(RideRiderFrame(in, in, polys, 2, out));
}

#define QUARTER_STRIDE        0x400
#define THREE_QUARTERS_STRIDE 0xC00
#define LEFT_FOOT  0
#define RIGHT_FOOT 1
#define LEFT_HAND  2
#define HEAD       3

/* offsets of 0 put a vertex's own position 128 below its byte */
static void Standing() {
  Frame(4);
  in->x = in->y = in->z = 0;
  in->tgeo = 0x1234;
  Vertex(LEFT_FOOT,  128 + RIDE_MIDDLE_X - 5, 128, 128);
  Vertex(RIGHT_FOOT, 128 + RIDE_MIDDLE_X + 5, 128, 128);
  Vertex(LEFT_HAND,  128 + RIDE_MIDDLE_X - RIDE_ARM_X - 5, 128 + RIDE_HIP_Y + 1, 128);
  Vertex(HEAD,       128 + RIDE_MIDDLE_X, 128 + RIDE_ARM_TOP_Y + 10, 128);
}

static int MountY(int idx) {
  return out->y - 128 + out->vertices[idx].y;
}

static int MountZ(int idx) {
  return out->z - 128 + out->vertices[idx].z;
}

static int ZAt(uint32_t phase, int idx) {
  RideMountFrame(in, phase, out);
  return MountZ(idx);
}

/* how far forward the vertex is at a quarter of the stride, against three quarters */
static int SwingAt(int idx) {
  return ZAt(QUARTER_STRIDE, idx) - ZAt(THREE_QUARTERS_STRIDE, idx);
}

UTEST(ride, his_feet_swing_opposite_ways) {
  Standing();
  ASSERT_NE(0, SwingAt(LEFT_FOOT));
  ASSERT_LT(SwingAt(LEFT_FOOT) * SwingAt(RIGHT_FOOT), 0);
}

UTEST(ride, his_arm_swings_against_his_leg) {
  Standing();
  ASSERT_NE(0, SwingAt(LEFT_HAND));
  ASSERT_LT(SwingAt(LEFT_FOOT) * SwingAt(LEFT_HAND), 0);
}

UTEST(ride, he_leans_into_his_run) {
  Standing();
  ASSERT_TRUE(RideMountFrame(in, 0, out));
  ASSERT_GT(MountZ(HEAD), 0);
  ASSERT_LT(MountY(HEAD), RIDE_ARM_TOP_Y + 10);
}

UTEST(ride, the_mount_is_drawn_from_the_standing_model) {
  Standing();
  RideMountFrame(in, 0, out);
  ASSERT_EQ(in->tgeo, out->tgeo);
  ASSERT_EQ(in->length, out->length);
}

UTEST(ride, a_model_too_big_to_copy_has_no_mount) {
  Standing();
  in->length = RIDE_MAX_VERTICES + 1;
  ASSERT_FALSE(RideMountFrame(in, 0, out));
}

#define PAGES 2
#define TEXTURE_PAGE 1
#define ENTRY_PAGE   0

static uint8_t pages[PAGES * PAGE_SIZE];

static page *Page(int idx, int type) {
  page *pg;

  pg = (page*)&pages[idx * PAGE_SIZE];
  pg->magic = MAGIC_PAGE;
  pg->type = type;
  pg->entry_count = 0;
  return pg;
}

static entry *Entry(page *pg, uint32_t offset, char *name) {
  entry *en;

  pg->entry_offsets[pg->entry_count++] = offset;
  en = (entry*)((uint8_t*)pg + offset);
  en->magic = MAGIC_ENTRY;
  en->eid = NSStringToEID(name);
  return en;
}

static void Pages() {
  memset(pages, 0, sizeof(pages));
  Entry(Page(0, ENTRY_PAGE), 0x100, "WiJuV");
  Entry(Page(1, ENTRY_PAGE), 0x400, "WiWaV");
}

UTEST(ride, an_entry_is_found_by_name_in_a_levels_pages) {
  Pages();
  ASSERT_EQ((void*)&pages[PAGE_SIZE + 0x400], (void*)RideFindEntry(pages, sizeof(pages), NSStringToEID("WiWaV")));
}

UTEST(ride, an_entry_not_in_the_pages_isnt_found) {
  Pages();
  ASSERT_EQ((void*)0, (void*)RideFindEntry(pages, sizeof(pages), NSStringToEID("WiK1V")));
}

UTEST(ride, a_texture_page_holds_no_entries) {
  Pages();
  Page(1, TEXTURE_PAGE);
  ASSERT_EQ((void*)0, (void*)RideFindEntry(pages, sizeof(pages), NSStringToEID("WiWaV")));
}

UTEST(ride, pages_cut_short_are_not_read_past) {
  Pages();
  ASSERT_EQ((void*)0, (void*)RideFindEntry(pages, PAGE_SIZE + 0x200, NSStringToEID("WiWaV")));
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
