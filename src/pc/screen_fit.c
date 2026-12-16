/*
 * fitting the game's picture into the window, as big as it goes, with black
 * bars at the sides or top and bottom for the rest. the picture is 4:3, as on
 * a tv, or with the widescreen setting as wide as the window
 */
#include "screen_fit.h"

#define PICTURE_ASPECT_W 4
#define PICTURE_ASPECT_H 3

/* whether the window is wider than a 4:3 picture, for its height */
static int IsWiderThanPicture(int window_w, int window_h) {
  return window_w * PICTURE_ASPECT_H > window_h * PICTURE_ASPECT_W;
}

static void CentreInWindow(int window_w, int window_h, screen_area *area) {
  area->x = (window_w - area->w) / 2;
  area->y = (window_h - area->h) / 2;
}

void FitPicture(int window_w, int window_h, screen_area *area) {
  if (IsWiderThanPicture(window_w, window_h)) {
    area->h = window_h;
    area->w = (window_h * PICTURE_ASPECT_W) / PICTURE_ASPECT_H;
  } else {
    area->w = window_w;
    area->h = (window_w * PICTURE_ASPECT_H) / PICTURE_ASPECT_W;
  }
  CentreInWindow(window_w, window_h, area);
}

/* a window narrower than 4:3 still gets a 4:3 picture: the level is never cut off at the sides */
void FitWidePicture(int window_w, int window_h, screen_area *area) {
  if (!IsWiderThanPicture(window_w, window_h)) {
    FitPicture(window_w, window_h, area);
    return;
  }
  area->w = window_w;
  area->h = window_h;
  CentreInWindow(window_w, window_h, area);
}

/* even, so the picture's middle is between two columns */
int PictureColumns(const screen_area *area) {
  int columns;

  if (area->h == 0) { return PICTURE_COLUMNS; }
  columns = (area->w * PICTURE_COLUMNS * PICTURE_ASPECT_H) / (area->h * PICTURE_ASPECT_W);
  return columns - (columns % 2);
}

int PictureLeftColumn(int columns) {
  return -columns / 2;
}

#define WINDOW_WIDTH      1024
#define WINDOW_WIDTH_WIDE 1366 /* 16:9 at the window's height */

int WindowWidth(int widescreen) {
  if (widescreen) { return WINDOW_WIDTH_WIDE; }
  return WINDOW_WIDTH;
}
