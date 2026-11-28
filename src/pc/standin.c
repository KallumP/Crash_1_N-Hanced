#include <stdlib.h>
#include <string.h>
#include <SDL2/SDL.h>
#include "standin.h"

#define LEVEL_SEPARATOR '@'
#define LEVEL_DIGITS_MAX 2

static int IsNameLetter(char c) {
  return SDL_isalnum(c) || c == '_' || c == '!';
}

static int IsAnimName(const char *name, size_t length) {
  size_t i;

  if (length != STANDIN_NAME_LENGTH || name[length-1] != STANDIN_ANIM_SUFFIX) { return 0; }
  for (i=0;i<length;i++) {
    if (!IsNameLetter(name[i])) { return 0; }
  }
  return 1;
}

static int ParseLevel(const char *digits, uint32_t *lid) {
  char *end;
  unsigned long value;

  if (*digits == 0 || strlen(digits) > LEVEL_DIGITS_MAX || !SDL_isxdigit(digits[0])) { return 0; }
  value = strtoul(digits, &end, 16);
  if (*end != 0 || value == 0 || value > LID_GAMEWIN) { return 0; }
  *lid = value;
  return 1;
}

/* "crash", or an animation and the level it's from: "BD10V@09"; returns 0 for anything else */
int StandInParseModel(const char *value, player_model *model) {
  const char *separator;
  uint32_t lid;

  if (SDL_strcasecmp(value, "crash") == 0) {
    model->anim[0] = 0;
    model->lid = 0;
    return 1;
  }
  separator = strchr(value, LEVEL_SEPARATOR);
  if (!separator || !IsAnimName(value, separator - value) || !ParseLevel(separator + 1, &lid)) { return 0; }
  memcpy(model->anim, value, STANDIN_NAME_LENGTH);
  model->anim[STANDIN_NAME_LENGTH] = 0;
  model->lid = lid;
  return 1;
}

int StandInIsCrash(const player_model *model) {
  return model->anim[0] == 0;
}

static int IsTextured(tgeo_texinfo *info) {
  return info->type == 1;
}

static uint32_t InfoWords(uint32_t *at) {
  return (IsTextured((tgeo_texinfo*)at) ? sizeof(tgeo_texinfo) : sizeof(tgeo_colinfo)) / sizeof(uint32_t);
}

/* texinfo_count is how many words they take, not how many there are */
#define EACH_INFO(header, at, word) \
  for (word=0, at=(uint32_t*)(header)->texinfos; word<(header)->texinfo_count; word+=InfoWords(at), at+=InfoWords(at))

/* textures still name their page (odd, as names are) until they're linked */
static int NamesItsPage(tgeo_texinfo *info) {
  return IsTextured(info) && (info->tpage & 1);
}

static int HasEveryPage(tgeo_header *header, standin_probe probe) {
  uint32_t *at, word;

  EACH_INFO(header, at, word) {
    if (NamesItsPage((tgeo_texinfo*)at) && !probe(((tgeo_texinfo*)at)->tpage)) { return 0; }
  }
  return 1;
}

/* as TgeoOnLoad does for the level's own models; 0, linking none, if the level hasn't every page */
int StandInLinkTextures(tgeo_header *header, standin_probe probe) {
  tgeo_texinfo *info;
  uint32_t *at, word;

  if (!HasEveryPage(header, probe)) { return 0; }
  EACH_INFO(header, at, word) {
    info = (tgeo_texinfo*)at;
    if (NamesItsPage(info))
      info->tpage = (uint32_t)probe(info->tpage);
  }
  return 1;
}

/* the game culls polygons facing away unless told not to, and a model it only shows from one side may have none on the other */
void StandInDrawBothSides(tgeo_header *header) {
  uint32_t *at, word;

  EACH_INFO(header, at, word)
    ((tgeo_colinfo*)at)->no_cull = 1;
}

entry *StandInClosedModel(entry *model, const svtx_frame *frame) { return 0; }
