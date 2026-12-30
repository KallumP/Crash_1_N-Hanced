#include <stdio.h>
#include <SDL2/SDL.h>
#include "utest.h"
#include "launcher/model_list.h"
#include "pc/borrow.h"
#include "pc/sequel_convert.h"

/*
 * the launcher's models against the game's own files (streams/, skipped without them): each is in the level it's
 * listed at, and every animation its character's moves name is in that level too, playing only frames it has. a
 * crash 2 or 3 model's level is its disc's extracted files converted, and it's skipped without them
 */
static uint8_t *LevelPages(const player_model *model, size_t *size) {
  char nsd[64], nsf[64];

  if (StandInIsSequel(model)) {
    StandInSequelLevelPath(model, nsf, sizeof(nsf));
    return SequelReadConverted(nsf, model->game, NSStringToEID(model->anim), size);
  }
  snprintf(nsd, sizeof(nsd), "streams/s%07x.nsd", model->lid);
  snprintf(nsf, sizeof(nsf), "streams/s%07x.nsf", model->lid);
  return BorrowReadLevelPages(nsd, nsf, size);
}

static int HaveSequelFiles(const player_model *model) {
  char nsf[64];
  FILE *file;

  StandInSequelLevelPath(model, nsf, sizeof(nsf));
  file = fopen(nsf, "rb");
  if (!file) { return 0; }
  fclose(file);
  return 1;
}

static int Skipped(const player_model *model) {
  return StandInIsCrash(model) || (StandInIsSequel(model) && !HaveSequelFiles(model));
}

static int HaveGameFiles(void) {
  FILE *file;

  file = fopen("streams/s0000009.nsd", "rb");
  if (!file) { return 0; }
  fclose(file);
  return 1;
}

static entry *Borrowed(uint8_t *pages, size_t size, const char *name) {
  entry *en;

  en = BorrowEntry(pages, size, NSStringToEID(name));
  if (en) { BorrowItemsToPointers(en); }
  return en;
}

/* a move's animation's frames ("LizgV:40-52"): inside the count it has, or all of them */
static int FramesFit(const char *anim, int count) {
  const char *colon;
  int first, last;

  colon = strchr(anim, ':');
  if (!colon) { return 1; }
  return SDL_sscanf(colon + 1, "%d-%d", &first, &last) == 2 && first >= 0 && last >= 0 && first < count
    && last < count;
}

/* each name its moves give is in pages, playing frames it has; the first that isn't, or 0 */
static const char *MissingMove(uint8_t *pages, size_t size, const char *model) {
  static char name[STANDIN_NAME_LENGTH+1];
  const char *anim;
  entry *en;
  int move, step, fits;

  for (move=0;move<STANDIN_MOVE_COUNT;move++) {
    for (step=0;(anim = StandInCharacterAnim(model, move, step));step++) {
      StandInAnimName(anim, name);
      if (StandInBuiltWalkPose(name)) { continue; }
      if (!(en = Borrowed(pages, size, name))) { return anim; }
      fits = FramesFit(anim, en->item_count);
      free(en);
      if (!fits) { return anim; }
    }
  }
  return 0;
}

static int SpriteFound(uint8_t *pages, size_t size, const player_model *model) {
  entry *code;
  int found;

  if (!(code = Borrowed(pages, size, model->anim))) { return 0; }
  found = StandInCodeSprite(code, model->sprite) != 0;
  free(code);
  return found;
}

/* the model its animation is drawn with, by name */
static int ModelOf(uint8_t *pages, size_t size, const char *anim_name, char model[STANDIN_NAME_LENGTH+1]) {
  entry *anim;

  if (!(anim = Borrowed(pages, size, anim_name))) { return 0; }
  SDL_strlcpy(model, NSEIDToString(reinterpret_cast<svtx_frame*>(anim->items[0])->tgeo), STANDIN_NAME_LENGTH+1);
  free(anim);
  return 1;
}

UTEST(model_data, every_listed_model_is_in_its_level) {
  char model[STANDIN_NAME_LENGTH+1];
  player_model chosen;
  uint8_t *pages;
  size_t size;
  int i, found;

  if (!HaveGameFiles()) { UTEST_SKIP("no game files in streams/"); }
  for (i=0;i<model_list_count;i++) {
    ASSERT_TRUE(StandInParseModel(model_list[i].value, &chosen));
    if (Skipped(&chosen)) { continue; }
    ASSERT_TRUE((pages = LevelPages(&chosen, &size)) != 0);
    found = StandInIsSprite(&chosen) ? SpriteFound(pages, size, &chosen) : ModelOf(pages, size, chosen.anim, model);
    free(pages);
    EXPECT_TRUE_MSG(found, model_list[i].value);
  }
}

UTEST(model_data, every_animation_a_listed_characters_moves_name_is_in_its_level) {
  char model[STANDIN_NAME_LENGTH+1];
  player_model chosen;
  const char *missing;
  uint8_t *pages;
  size_t size;
  int i;

  if (!HaveGameFiles()) { UTEST_SKIP("no game files in streams/"); }
  for (i=0;i<model_list_count;i++) {
    ASSERT_TRUE(StandInParseModel(model_list[i].value, &chosen));
    if (Skipped(&chosen) || StandInIsSprite(&chosen)) { continue; }
    ASSERT_TRUE((pages = LevelPages(&chosen, &size)) != 0);
    missing = ModelOf(pages, size, chosen.anim, model) ? MissingMove(pages, size, model) : 0;
    free(pages);
    EXPECT_TRUE_MSG(missing == 0, missing ? missing : "");
  }
}

/* the listed crash 2 and 3 models that are drawn as they are: skeleton crash, and crates of one frame */
static int NeedsNoProfile(const char *model) {
  static const char *const models[] = { "Cdko2", "Bn102", "Bo103" };
  size_t i;

  for (i=0;i<sizeof(models)/sizeof(models[0]);i++) {
    if (SDL_strcmp(models[i], model) == 0) { return 1; }
  }
  return 0;
}

static int HasProfile(const char *model) {
  return StandInCharacterAnim(model, STANDIN_MOVE_IDLE, 0) || StandInModelSize(model) != 100
    || StandInFloatHeightY(model);
}

UTEST(model_data, every_listed_crash_2_or_3_model_has_its_moves_size_or_float) {
  char model[STANDIN_NAME_LENGTH+1];
  player_model chosen;
  uint8_t *pages;
  size_t size;
  int i, found;

  for (i=0;i<model_list_count;i++) {
    ASSERT_TRUE(StandInParseModel(model_list[i].value, &chosen));
    if (!StandInIsSequel(&chosen) || Skipped(&chosen)) { continue; }
    ASSERT_TRUE((pages = LevelPages(&chosen, &size)) != 0);
    found = ModelOf(pages, size, chosen.anim, model);
    free(pages);
    ASSERT_TRUE(found);
    EXPECT_TRUE_MSG(HasProfile(model) || NeedsNoProfile(model), model);
  }
}
