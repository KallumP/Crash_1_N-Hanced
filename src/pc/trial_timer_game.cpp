#include "trial_timer_game.h"
#include "gfx.h"
#include "globals.h"
#include "gool.h"
#include "pc/boxhud.h"
#include "pc/gfx/gl.h"
#include "pc/gfx/soft.h"

/* the screen's bottom left */
#define TIMER_X (-236 << 8)
#define TIMER_Y (-84 << 8)
#define TIMER_SIZE_PERCENT 47 /* of the hud's digits: even 99:59.99 is clear of the pause text */
#define TIMER_NEARNESS 0x7FF /* the last slot drawn, so in front of everything, a first person view's ground too */
#define TEXT_DEPTH_MOST 0x3C00 /* as the game's text */

extern sw_transform_struct params;
extern mat16 ms_rot;
extern uint32_t screen_proj;

/* the lives counter's: they're there, off the screen, even with the hud away */
static gool_object *HudDigits() {
  gool_object *digits;

  if (!life_hud || ISERRORCODE(life_hud) || life_hud->handle.type != GOOL_OBJECT_HANDLE_TYPE) { return 0; }
  digits = life_hud->children;
  if (!digits || !digits->anim_seq || digits->anim_seq->type != GOOL_ANIM_TYPE_TEXT) { return 0; }
  return digits;
}

/* the matrix GfxTransformFont... put the characters on the screen with */
static int SetTextMatrix(const gool_object *digits) {
  gool_vectors place;

  place = digits->vectors;
  place.trans = { TIMER_X, TIMER_Y, 0 };
  place.scale.x = place.scale.y = place.scale.z = HUD_DIGITS_SCALE * TIMER_SIZE_PERCENT / 100;
  return SwCalcSpriteRotMatrix(&place, reinterpret_cast<gool_vectors*>(&cam_trans_prev), GOOL_FLAG_2D, 0, &ms_rot,
    screen_proj, TEXT_DEPTH_MOST, &params);
}

static bound2 BoundOf(const trial_timer_place *place, const gool_glyph *glyph) {
  bound2 bound;

  bound.p1.x = place->x;
  bound.p2.x = place->x + place->width;
  bound.p2.y = glyph->height;
  bound.p1.y = bound.p2.y - FONT_CHAR_SIZE;
  return bound;
}

static void DrawDigit(gool_object *digits, gool_font *font, char c, const trial_timer_place *place) {
  gool_glyph *glyph;
  bound2 bound;

  glyph = &font->glyphs[c - ' '];
  bound = BoundOf(place, glyph);
  GfxTransformFontChar(digits, glyph, TIMER_NEARNESS, font->tpage, &bound, GLGetPrimsTail(), 1);
}

static void DrawPunctuation(gool_object *digits, gool_font *font, char c, const trial_timer_place *place) {
  gool_glyph *like_glyph;
  bound2 bound;

  like_glyph = &font->glyphs['1' - ' '];
  bound = BoundOf(place, like_glyph);
  GfxTransformFontMadeChar(digits, c, like_glyph, TIMER_NEARNESS, &bound, GLGetPrimsTail(), 1);
}

void TrialTimerDraw(const trial_timer *timer) {
  char text[TRIAL_TIMER_TEXT_MAX];
  gool_object *digits;
  gool_font *font;
  trial_timer_place place;

  digits = HudDigits();
  if (!digits || !SetTextMatrix(digits)) { return; }
  font = GoolTextFont(digits, &digits->anim_seq->t);
  TrialTimerText(text, sizeof(text), timer->frames);
  for (int i = 0; text[i]; i++) {
    place = TrialTimerPlaceOf(text, i, font->glyphs['0' - ' '].width);
    if (TrialTimerIsDigit(text[i])) { DrawDigit(digits, font, text[i], &place); }
    else { DrawPunctuation(digits, font, text[i], &place); }
  }
}
