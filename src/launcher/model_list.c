#include <SDL2/SDL.h>
#include "model_list.h"

#define CRASH      "Crash"
#define CHARACTERS "Characters"
#define CREATURES  "Creatures"
#define CRATES     "Crates"
#define PICKUPS    "Pickups"

const model_choice model_list[] = {
  { CRASH,      "Crash",                "crash"    },
  { CHARACTERS, "Aku Aku",              "WD10V@03" },
  { CHARACTERS, "Cortex",               "CS1BV@34" }, /* in his bonus rounds */
  { CHARACTERS, "N. Brio",              "BS1rV@1b" },
  { CHARACTERS, "Mutant N. Brio",       "BM1rV@1b" },
  { CHARACTERS, "Papu Papu",            "ChA1V@0a" },
  { CHARACTERS, "Ripper Roo",           "RS1nV@17" },
  { CHARACTERS, "Koala Kong",           "KS1xV@21" },
  { CHARACTERS, "Pinstripe",            "PinSV@08" },
  { CHARACTERS, "Tawna",                "Ta1BV@24" },
  { CHARACTERS, "Tawna and Crash",      "Ta1VV@39" }, /* the ending: he carries her */
  { CHARACTERS, "Native",               "Na1iV@12" },
  { CHARACTERS, "Hog Wild native",      "Na1hV@11" },
  { CHARACTERS, "Village native's spear", "NS1hV@11" }, /* poked up from behind a hut */
  { CHARACTERS, "Lab assistant",        "LW1FV@29" },
  { CHARACTERS, "Lab assistant (Stormy Ascent)", "LW1EV@22" }, /* with his test tubes */
  { CHARACTERS, "Toxic Waste worker",   "FaS1V@07" },
  { CHARACTERS, "Gunman",               "SliLV@03" },
  { CREATURES,  "Crab",                 "Cr19V@09" },
  { CREATURES,  "Turtle",               "Tu19V@09" },
  { CREATURES,  "Monkey",               "Mo1fV@12" },
  { CREATURES,  "Warthog",              "WarHV@14" },
  { CREATURES,  "Lizard",               "LizgV@20" },
  { CREATURES,  "Iguana",               "Ig1wV@20" },
  { CREATURES,  "Spider",               "Sp1sV@1c" },
  { CREATURES,  "Dog",                  "GD15V@06" },
  { CREATURES,  "Venus flytrap",        "JuPcV@0c" },
  { CREATURES,  "Butterfly",            "JuB9V@09" },
  { CREATURES,  "Bat",                  "Ba1sV@1c" },
  { CREATURES,  "Spiked robot",         "PREAV@03" },
  { CREATURES,  "Robot",                "PRSSV@03" },
  { CREATURES,  "River plant",          "RV1fV@0f" },
  { CRATES,     "Crate",                "BN10V@03" },
  { CRATES,     "? crate",              "Bp10V@03" },
  { CRATES,     "Extra life crate",     "BL10V@03" },
  { CRATES,     "Aku Aku crate",        "BD10V@03" },
  { CRATES,     "Arrow crate",          "BS10V@03" },
  { CRATES,     "Bounce crate",         "BF10V@03" },
  { CRATES,     "Checkpoint crate",     "BC10V@03" },
  { CRATES,     "TNT crate",            "BT10V@03" },
  { CRATES,     "Iron crate",           "BI10V@03" },
  { CRATES,     "Iron ! crate",         "BA10V@03" },
  { CRATES,     "Outline crate",        "BG10V@03" },
  { PICKUPS,    "Wumpa fruit",          "FruiC#0@09" },
  { PICKUPS,    "Extra life",           "FruiC#2@09" },
  { PICKUPS,    "Tawna token",          "FruiC#5@09" },
  { PICKUPS,    "N. Brio token",        "FruiC#4@15" },
  { PICKUPS,    "Cortex token",         "FruiC#3@1d" },
  { PICKUPS,    "Clear gem",            "Gc10V@03" },
  { PICKUPS,    "Blue gem",             "Ge10V@03" },
  { PICKUPS,    "Red gem",              "Ge20V@14" },
  { PICKUPS,    "Orange gem",           "Ge30V@0f" },
  { PICKUPS,    "Purple gem",           "Ge40V@13" },
  { PICKUPS,    "Green gem",            "Ge50V@0c" },
  { PICKUPS,    "Yellow gem",           "Ge60V@12" },
  { PICKUPS,    "Key",                  "Gk10V@24" },
};
const int model_list_count = sizeof(model_list) / sizeof(model_list[0]);

/* the same animation, or the same object's same sprite, is the same model, whichever level it's taken from */
static int SameAnimation(const player_model *model, const char *value) {
  player_model listed;

  StandInParseModel(value, &listed);
  return SDL_strcmp(model->anim, listed.anim) == 0 && model->sprite == listed.sprite;
}

int ModelListFind(const player_model *model) {
  int i;

  for (i=0;i<model_list_count;i++) {
    if (SameAnimation(model, model_list[i].value)) { return i; }
  }
  return -1;
}

/* the list's name for it, or else its code, written into code */
const char *ModelListName(const player_model *model, char code[STANDIN_VALUE_MAX]) {
  int idx;

  idx = ModelListFind(model);
  if (idx >= 0) { return model_list[idx].name; }
  StandInFormatModel(model, code);
  return code;
}

static int HeadingIdx(const char *heading, const char *headings[], int count) {
  int i;

  for (i=0;i<count;i++) {
    if (SDL_strcmp(headings[i], heading) == 0) { return i; }
  }
  return -1;
}

/* each once, in the order they're first listed */
int ModelListHeadings(const char *headings[MODEL_LIST_HEADINGS_MAX]) {
  int i, count;

  count = 0;
  for (i=0;i<model_list_count && count<MODEL_LIST_HEADINGS_MAX;i++) {
    if (HeadingIdx(model_list[i].group, headings, count) < 0)
      headings[count++] = model_list[i].group;
  }
  return count;
}

/* the heading it's under, of the count in headings; -1 if the list hasn't it */
int ModelListHeadingOf(const player_model *model, const char *headings[], int count) {
  int idx;

  idx = ModelListFind(model);
  if (idx < 0) { return -1; }
  return HeadingIdx(model_list[idx].group, headings, count);
}
