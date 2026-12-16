#include "utest.h"
#include "pc/screen_fit.h"

/* the area FitPicture gives for a window w by h */
static screen_area FitFor(int w, int h) {
  screen_area area;

  FitPicture(w, h, &area);
  return area;
}

UTEST(screen_fit, a_4_by_3_window_is_filled) {
  screen_area area = FitFor(1024, 768);

  ASSERT_EQ(0, area.x);
  ASSERT_EQ(0, area.y);
  ASSERT_EQ(1024, area.w);
  ASSERT_EQ(768, area.h);
}

UTEST(screen_fit, a_wide_screen_has_bars_at_the_sides) {
  screen_area area = FitFor(1920, 1080);

  ASSERT_EQ(240, area.x);
  ASSERT_EQ(0, area.y);
  ASSERT_EQ(1440, area.w);
  ASSERT_EQ(1080, area.h);
}

UTEST(screen_fit, a_tall_window_has_bars_at_the_top_and_bottom) {
  screen_area area = FitFor(800, 1000);

  ASSERT_EQ(0, area.x);
  ASSERT_EQ(200, area.y);
  ASSERT_EQ(800, area.w);
  ASSERT_EQ(600, area.h);
}

UTEST(screen_fit, a_minimised_window_has_no_area) {
  screen_area area = FitFor(0, 0);

  ASSERT_EQ(0, area.w);
  ASSERT_EQ(0, area.h);
}

/* the area FitWidePicture gives for a window w by h */
static screen_area WideFitFor(int w, int h) {
  screen_area area;

  FitWidePicture(w, h, &area);
  return area;
}

UTEST(screen_fit, a_wide_picture_fills_a_wide_screen) {
  screen_area area = WideFitFor(1920, 1080);

  ASSERT_EQ(0, area.x);
  ASSERT_EQ(0, area.y);
  ASSERT_EQ(1920, area.w);
  ASSERT_EQ(1080, area.h);
}

UTEST(screen_fit, a_wide_picture_in_a_tall_window_has_bars_at_the_top_and_bottom) {
  screen_area area = WideFitFor(800, 1000);

  ASSERT_EQ(0, area.x);
  ASSERT_EQ(200, area.y);
  ASSERT_EQ(800, area.w);
  ASSERT_EQ(600, area.h);
}

UTEST(screen_fit, a_4_by_3_area_is_512_columns_wide) {
  screen_area area = FitFor(1024, 768);

  ASSERT_EQ(512, PictureColumns(&area));
}

UTEST(screen_fit, a_16_by_9_area_is_682_columns_wide) {
  screen_area area = WideFitFor(1920, 1080);

  ASSERT_EQ(682, PictureColumns(&area));
}

UTEST(screen_fit, an_area_has_an_even_number_of_columns) {
  screen_area area = WideFitFor(1366, 768);

  ASSERT_EQ(682, PictureColumns(&area));
}

UTEST(screen_fit, a_minimised_windows_area_is_512_columns_wide) {
  screen_area area = WideFitFor(0, 0);

  ASSERT_EQ(512, PictureColumns(&area));
}

UTEST(screen_fit, the_window_is_4_by_3) {
  ASSERT_EQ(1024, WindowWidth(0));
}

UTEST(screen_fit, a_widescreen_window_is_16_by_9) {
  ASSERT_EQ(1366, WindowWidth(1));
}

UTEST(screen_fit, a_pictures_middle_is_the_screens) {
  ASSERT_EQ(-341, PictureLeftColumn(682));
}
