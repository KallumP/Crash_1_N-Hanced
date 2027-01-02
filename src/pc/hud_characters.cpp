/*
 * the hud's made characters (pc), see hud_characters.h
 */
#include "hud_characters.h"

#define SLASH_BOTTOM_X     (SLASH_WIDTH * 0.15f) /* the stroke runs from here at the bottom */
#define SLASH_TOP_X        (SLASH_WIDTH * 0.85f) /* to here at the top */
#define SLASH_HALF_STROKE  4.0f                  /* the stroke's half width, in pixels */

typedef struct { uint8_t r, g, b; } hud_colour;

/* the digits' shading, sampled from the game: full red, with green from about 120 at the top to 8 */
static const hud_colour shade_top    = { 255, 120, 0 };  /* the digits' orange */
static const hud_colour shade_bottom = { 255, 8,   0 };  /* and red */
static const hud_colour outline_black  = { 0,   0,   0 };

/* is the centre of pixel x, y within reach of the stroke's middle line? (squared, so no sqrt) */
static int SlashWithin(int x, int y, float reach) {
  float dx, dy, px, py, cross;

  dx = SLASH_TOP_X - SLASH_BOTTOM_X;
  dy = -(float)HUD_CHARACTER_HEIGHT;
  px = (x + 0.5f) - SLASH_BOTTOM_X;
  py = (y + 0.5f) - HUD_CHARACTER_HEIGHT;
  cross = (px * dy) - (py * dx);
  return (cross * cross) <= (reach * reach) * ((dx * dx) + (dy * dy));
}

/* is row y away from the top and bottom ends, where the outline closes the stroke? */
static int SlashInsideEnds(int y) {
  return y >= HUD_CHARACTER_OUTLINE && y < HUD_CHARACTER_HEIGHT - HUD_CHARACTER_OUTLINE;
}

/* a character's colour on row y: orange at the top to red at the bottom */
static hud_colour HudShade(int y) {
  hud_colour c;
  float t;

  t = (float)y / (HUD_CHARACTER_HEIGHT - 1);
  c.r = (uint8_t)(shade_top.r + ((shade_bottom.r - shade_top.r) * t));
  c.g = (uint8_t)(shade_top.g + ((shade_bottom.g - shade_top.g) * t));
  c.b = (uint8_t)(shade_top.b + ((shade_bottom.b - shade_top.b) * t));
  return c;
}

static void SetPixel(uint8_t *pixel, hud_colour c, uint8_t alpha) {
  pixel[0] = c.r;
  pixel[1] = c.g;
  pixel[2] = c.b;
  pixel[3] = alpha;
}

/* colour one pixel: the stroke, its outline, or clear */
static void SlashPaintPixel(uint8_t *pixel, int x, int y) {
  if (SlashWithin(x, y, SLASH_HALF_STROKE) && SlashInsideEnds(y))
    SetPixel(pixel, HudShade(y), 255);
  else if (SlashWithin(x, y, SLASH_HALF_STROKE + HUD_CHARACTER_OUTLINE))
    SetPixel(pixel, outline_black, 255);
  else
    SetPixel(pixel, outline_black, 0);
}

/* draw the slash into rgba: SLASH_WIDTH by HUD_CHARACTER_HEIGHT pixels, 4 bytes each */
void SlashImage(uint8_t *rgba) {
  int x, y;

  for (y = 0; y < HUD_CHARACTER_HEIGHT; y++) {
    for (x = 0; x < SLASH_WIDTH; x++)
      SlashPaintPixel(&rgba[((y * SLASH_WIDTH) + x) * 4], x, y);
  }
}

static int DotWithin(int x, int y, int dot_y, int reach) {
  float dx, dy;

  dx = (x + 0.5f) - DOTS_WIDTH / 2;
  dy = (y + 0.5f) - dot_y;
  return dx*dx + dy*dy <= reach*reach;
}

static void DotPaint(uint8_t *rgba, int dot_y) {
  uint8_t *pixel;
  int x, y;

  for (y = 0; y < HUD_CHARACTER_HEIGHT; y++) {
    for (x = 0; x < DOTS_WIDTH; x++) {
      pixel = &rgba[((y * DOTS_WIDTH) + x) * 4];
      if (DotWithin(x, y, dot_y, DOT_RADIUS))
        SetPixel(pixel, HudShade(y), 255);
      else if (DotWithin(x, y, dot_y, DOT_RADIUS + HUD_CHARACTER_OUTLINE))
        SetPixel(pixel, outline_black, 255);
    }
  }
}

static void DotsClear(uint8_t *rgba) {
  memset(rgba, 0, DOTS_WIDTH * HUD_CHARACTER_HEIGHT * 4);
}

void PointImage(uint8_t *rgba) {
  DotsClear(rgba);
  DotPaint(rgba, LOWER_DOT_Y);
}

void ColonImage(uint8_t *rgba) {
  DotsClear(rgba);
  DotPaint(rgba, UPPER_DOT_Y);
  DotPaint(rgba, LOWER_DOT_Y);
}
