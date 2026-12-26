#include "utest.h"
#include "pc/gfx/sheet.h"

static texture_sheet sheet;

UTEST(sheet, an_atlas_goes_in_the_top_left_inside_a_border) {
  SheetStart(&sheet, 64, 64);
  ASSERT_EQ(0, SheetAdd(&sheet, 20, 10));
  ASSERT_EQ(1, sheet.regions[0].x);
  ASSERT_EQ(1, sheet.regions[0].y);
}

UTEST(sheet, the_next_goes_beside_it_past_both_borders) {
  SheetStart(&sheet, 64, 64);
  SheetAdd(&sheet, 20, 10);
  ASSERT_EQ(1, SheetAdd(&sheet, 20, 10));
  ASSERT_EQ(23, sheet.regions[1].x);
  ASSERT_EQ(1, sheet.regions[1].y);
}

UTEST(sheet, one_too_wide_for_the_shelf_starts_the_next_below_the_tallest) {
  SheetStart(&sheet, 64, 64);
  SheetAdd(&sheet, 40, 10);
  SheetAdd(&sheet, 10, 16);
  ASSERT_EQ(2, SheetAdd(&sheet, 30, 10));
  ASSERT_EQ(1, sheet.regions[2].x);
  ASSERT_EQ(19, sheet.regions[2].y); /* below the 16 tall one and its border */
}

UTEST(sheet, a_shelf_is_as_tall_as_its_tallest_atlas_not_its_last) {
  SheetStart(&sheet, 64, 64);
  SheetAdd(&sheet, 10, 16);
  SheetAdd(&sheet, 10, 4);
  SheetAdd(&sheet, 50, 10);
  ASSERT_EQ(19, sheet.regions[2].y); /* below the 16 tall one and its border */
}

UTEST(sheet, an_atlas_as_wide_as_the_room_left_fits_on_the_shelf) {
  SheetStart(&sheet, 64, 64);
  SheetAdd(&sheet, 20, 10);
  ASSERT_EQ(1, SheetAdd(&sheet, 40, 10)); /* 22 + 42 is all 64 */
  ASSERT_EQ(1, sheet.regions[1].y);
}

UTEST(sheet, an_atlas_as_tall_as_the_room_left_fits) {
  SheetStart(&sheet, 64, 24);
  ASSERT_EQ(0, SheetAdd(&sheet, 10, 22));
}

UTEST(sheet, an_atlas_past_the_most_regions_isnt_added) {
  int i;

  SheetStart(&sheet, 4096, 4096);
  for (i=0;i<SHEET_REGIONS_MAX;i++)
    SheetAdd(&sheet, 1, 1);
  ASSERT_EQ(-1, SheetAdd(&sheet, 1, 1));
}

UTEST(sheet, an_atlas_that_doesnt_fit_isnt_added) {
  SheetStart(&sheet, 64, 64);
  ASSERT_EQ(-1, SheetAdd(&sheet, 64, 10)); /* no room for its border */
  SheetAdd(&sheet, 60, 60);
  ASSERT_EQ(-1, SheetAdd(&sheet, 10, 10));
}

UTEST(sheet, an_atlas_uv_is_mapped_into_the_sheet) {
  float u, v;

  SheetStart(&sheet, 64, 32);
  SheetAdd(&sheet, 20, 10);
  SheetAdd(&sheet, 20, 10); /* at 23, 1 */
  SheetUv(&sheet, 1, 0.5f, 1.0f, &u, &v);
  ASSERT_NEAR(33.0f / 64, u, 0.0001f); /* 23 + half of 20 */
  ASSERT_NEAR(11.0f / 32, v, 0.0001f); /* 1 + all of 10 */
}

UTEST(sheet, the_height_used_reaches_the_bottom_of_the_lowest_shelf_with_its_borders) {
  SheetStart(&sheet, 64, 64);
  ASSERT_EQ(0, SheetUsedHeight(&sheet));
  SheetAdd(&sheet, 40, 10);
  SheetAdd(&sheet, 10, 16);
  SheetAdd(&sheet, 30, 10); /* on the next shelf, at 18 */
  ASSERT_EQ(30, SheetUsedHeight(&sheet));
}
