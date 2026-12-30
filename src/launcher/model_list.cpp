#include <SDL2/SDL.h>
#include "model_list.h"

#define CRASH      "Crash"
#define CHARACTERS "Characters"
#define ENEMIES    "Enemies"
#define CRATES     "Crates"
#define PICKUPS    "Pickups"

const model_choice model_list[] = {
  { CRASH,      "Crash",                "crash"    },
  { CHARACTERS, "Papu Papu",            "ChA1V@0a" },
  { CHARACTERS, "Ripper Roo",           "RS1nV@17" },
  { CHARACTERS, "Koala Kong",           "KS1xV@21" },
  { CHARACTERS, "Pinstripe",            "PinSV@08" },
  { CHARACTERS, "N. Brio",              "BS1rV@1b" },
  { CHARACTERS, "Mutant N. Brio",       "BM1rV@1b" },
  { CHARACTERS, "Cortex",               "CS1BV@34" }, /* in his bonus rounds */
  { CHARACTERS, "Tawna",                "Ta1BV@24" },
  { CHARACTERS, "Tawna and Crash",      "Ta1VV@39" }, /* the ending: he carries her */
  { ENEMIES,    "Native",               "Na1iV@12" },
  { ENEMIES,    "Spit roast hog",       "NS1hV@11" },
  { ENEMIES,    "Lab assistant",        "LW1FV@29" },
  { ENEMIES,    "Lab assistant (Stormy Ascent)", "LW1EV@22" }, /* with his test tubes */
  { ENEMIES,    "Toxic Waste worker",   "FaS1V@07" },
  { ENEMIES,    "Gunman",               "SliLV@03" },
  { ENEMIES,    "Crab",                 "Cr19V@09" },
  { ENEMIES,    "Turtle",               "Tu19V@09" },
  { ENEMIES,    "Monkey",               "Mo1fV@12" },
  { ENEMIES,    "Warthog",              "WarHV@14" },
  { ENEMIES,    "Lizard",               "LizgV@20" },
  { ENEMIES,    "Walking lizard",       "Ig1wV@20" },
  { ENEMIES,    "Spider",               "Sp1sV@1c" },
  { ENEMIES,    "Dog (cut)",            "GD15V@06" }, /* in the game's files, not its levels */
  { ENEMIES,    "Venus flytrap",        "JuPcV@0c" },
  { ENEMIES,    "Butterfly",            "JuB9V@09" },
  { ENEMIES,    "Bat",                  "Ba1sV@1c" },
  { ENEMIES,    "Spiked robot",         "PREAV@03" },
  { ENEMIES,    "Robot",                "PRSSV@03" },
  { ENEMIES,    "Camera robot",         "Psr5V@05" },
  { ENEMIES,    "River plant",          "RV1fV@0f" },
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
  { PICKUPS,    "Aku Aku",              "WD10V@03" },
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
  { CHARACTERS, "Crash",                  "Cr10V@c2:20" },
  { CHARACTERS, "Coco",                   "SW1EV@c2:28" },
  { CHARACTERS, "Cortex",                 "Co57V@c2:07" },
  { CHARACTERS, "N. Gin",                 "NI1sV@c2:1c" },
  { CHARACTERS, "N. Brio",                "BW1EV@c2:28" },
  { CHARACTERS, "Tiny Tiger",             "Tz23V@c2:03" },
  { CHARACTERS, "Ripper Roo",             "Ro66V@c2:06" },
  { CHARACTERS, "Komodo Joe",             "Kj18V@c2:08" },
  { CHARACTERS, "Komodo Moe",             "Km58V@c2:08" },
  { CHARACTERS, "Polar",                  "Cf1tV@c2:1d" },
  { CHARACTERS, "Angel Crash",            "CdA0V@c2:03" },
  { CHARACTERS, "Skeleton Crash",         "CdkoV@c2:0a" },
  { ENEMIES,    "Lumberjack",             "LJ1lV@c2:15" },
  { ENEMIES,    "Welder",                 "We1aV@c2:0a" },
  { ENEMIES,    "Digger",                 "AB10V@c2:17" },
  { ENEMIES,    "Space lab assistant",    "SL1iV@c2:12" },
  { ENEMIES,    "Gorilla",                "Go3fV@c2:0f" },
  { ENEMIES,    "Monkey",                 "Mo1fV@c2:0f" },
  { ENEMIES,    "Polar bear",             "Pa2nV@c2:17" },
  { ENEMIES,    "Penguin",                "Pe2eV@c2:11" },
  { ENEMIES,    "Seal",                   "Se1tV@c2:1d" },
  { ENEMIES,    "Orca",                   "Or1tV@c2:1d" },
  { ENEMIES,    "Porcupine",              "Po1eV@c2:0e" },
  { ENEMIES,    "Armadillo",              "Ar3lV@c2:17" },
  { ENEMIES,    "Turtle",                 "Tu1lV@c2:17" },
  { ENEMIES,    "Spiked turtle",          "Ts1lV@c2:17" },
  { ENEMIES,    "Lizard",                 "Ig1lV@c2:17" },
  { ENEMIES,    "Frilled lizard",         "Lp3cV@c2:0c" },
  { ENEMIES,    "Hippo",                  "Hp1pV@c2:19" },
  { ENEMIES,    "Piranha",                "Pa1pV@c2:19" },
  { ENEMIES,    "Crab",                   "Cr1FV@c2:29" },
  { ENEMIES,    "Mouse",                  "Pb1cV@c2:0c" },
  { ENEMIES,    "Horned rat",             "Ra1aV@c2:0a" },
  { ENEMIES,    "Rat",                    "Sw2bV@c2:1e" },
  { ENEMIES,    "Vulture",                "Di1bV@c2:1e" },
  { ENEMIES,    "Bee",                    "Be1lV@c2:15" },
  { ENEMIES,    "Butterfly",              "JuBbV@c2:1c" },
  { ENEMIES,    "Venus flytrap",          "Ep1nV@c2:15" },
  { ENEMIES,    "Walking robot",          "Rw1gV@c2:10" },
  { ENEMIES,    "Robot bug",              "Sc1aV@c2:0a" },
  { CRATES,     "Reinforced crate",       "Bs10V@c2:03" },
  { CRATES,     "Nitro crate",            "Bn10V@c2:03" },
  { CRATES,     "Nitro ! crate",          "Ba10V@c2:03" },
  { CRATES,     "Iron arrow crate",       "BS20V@c2:03" },
  { PICKUPS,    "Aku Aku",                "WD10V@c2:02" },
  { PICKUPS,    "Golden Aku Aku",         "WD30V@c2:02" },
  { PICKUPS,    "Crystal",                "Cry1V@c2:02" },
  { CHARACTERS, "Crash",                  "Cr10V@c3:02" },
  { CHARACTERS, "Coco",                   "Si10V@c3:0a" },
  { CHARACTERS, "Fake Crash",             "FC10V@c3:0b" },
  { CHARACTERS, "Cortex",                 "Cs2FV@c3:29" },
  { CHARACTERS, "N. Tropy",               "Nn54V@c3:04" },
  { CHARACTERS, "N. Gin",                 "Ne55V@c3:05" },
  { CHARACTERS, "Dingodile",              "DS13V@c3:03" },
  { CHARACTERS, "Tiny Tiger",             "Tj76V@c3:06" },
  { CHARACTERS, "Uka Uka",                "UC17V@c3:07" },
  { CHARACTERS, "Pura",                   "Ti1aV@c3:0a" },
  { CHARACTERS, "Polar",                  "BR2EV@c3:28" },
  { CHARACTERS, "Baby T",                 "Dc8cV@c3:10" },
  { ENEMIES,    "Wizard",                 "WA1fV@c3:0f" },
  { ENEMIES,    "Knight",                 "Kn10V@c3:0b" },
  { ENEMIES,    "Frog",                   "FrobV@c3:0b" },
  { ENEMIES,    "Frog prince",            "Fd7bV@c3:0b" },
  { ENEMIES,    "Goat",                   "Goa0V@c3:0b" },
  { ENEMIES,    "Chicken",                "CRDbV@c3:0b" },
  { ENEMIES,    "Guard",                  "Gu1aV@c3:0a" },
  { ENEMIES,    "Bricklayer",             "StuaV@c3:0a" },
  { ENEMIES,    "Water carrier",          "Wa10V@c3:11" },
  { ENEMIES,    "Swordsman",              "Sw1mV@c3:1a" },
  { ENEMIES,    "Scimitar guard",         "Gu3mV@c3:16" },
  { ENEMIES,    "Club giant",             "GiabV@c3:1d" },
  { ENEMIES,    "Vase carrier",           "VA1mV@c3:16" },
  { ENEMIES,    "Vase monkey",            "VA4mV@c3:16" },
  { ENEMIES,    "Scorpion",               "ScomV@c3:16" },
  { ENEMIES,    "Egyptian lab assistant", "SA2iV@c3:12" },
  { ENEMIES,    "Mummy",                  "Mu1AV@c3:24" },
  { ENEMIES,    "Spiked mummy",           "Ga1AV@c3:24" },
  { ENEMIES,    "Cobra",                  "Cb1AV@c3:24" },
  { ENEMIES,    "Crocodile",              "CroAV@c3:24" },
  { ENEMIES,    "Lion",                   "TS36V@c3:06" },
  { ENEMIES,    "Triceratops",            "TctcV@c3:0c" },
  { ENEMIES,    "Pterodactyl",            "Pt2CV@c3:26" },
  { ENEMIES,    "Dinosaur egg",           "De3cV@c3:10" },
  { ENEMIES,    "Shark",                  "Sh1eV@c3:0e" },
  { ENEMIES,    "Eel",                    "Ee1eV@c3:0e" },
  { ENEMIES,    "Pufferfish",             "Pu1eV@c3:0e" },
  { ENEMIES,    "Butterfly",              "Bf2bV@c3:0b" },
  { ENEMIES,    "Robot",                  "Me2rV@c3:23" },
  { ENEMIES,    "Flying saucer",          "Uf1rV@c3:1b" },
  { ENEMIES,    "Police car",             "Cp1kV@c3:14" },
  { CRATES,     "Iron checkpoint crate",  "Bo10V@c3:0c" },
  { PICKUPS,    "Aku Aku",                "WD10V@c3:02" },
  { PICKUPS,    "Crystal",                "Cry1V@c3:02" },
};
const int model_list_count = sizeof(model_list) / sizeof(model_list[0]);

/* the same game's same animation, or the same object's same sprite, is the same model, whichever level it's taken
   from */
static int SameAnimation(const player_model *model, const char *value) {
  player_model listed;

  StandInParseModel(value, &listed);
  return SDL_strcmp(model->anim, listed.anim) == 0 && model->sprite == listed.sprite && model->game == listed.game;
}

int ModelListFind(const player_model *model) {
  int i;

  for (i=0;i<model_list_count;i++) {
    if (SameAnimation(model, model_list[i].value)) { return i; }
  }
  return -1;
}

/* the list's name for it, with its game if it isn't crash 1's, or else its code; text is there to write it in */
const char *ModelListName(const player_model *model, char text[MODEL_LIST_NAME_MAX]) {
  int idx;

  idx = ModelListFind(model);
  if (idx >= 0 && !StandInIsSequel(model)) { return model_list[idx].name; }
  if (idx >= 0) {
    SDL_snprintf(text, MODEL_LIST_NAME_MAX, "%s (Crash %d)", model_list[idx].name, model->game);
    return text;
  }
  StandInFormatModel(model, text);
  return text;
}

int ModelListIsUnder(int idx, const char *heading, int game) {
  player_model model;

  if (SDL_strcmp(model_list[idx].group, heading) != 0) { return 0; }
  return StandInParseModel(model_list[idx].value, &model) && model.game == game;
}

int ModelListIsCrashHeading(const char *heading) {
  player_model crash;

  StandInParseModel("crash", &crash);
  return ModelListFind(&crash) >= 0 && SDL_strcmp(model_list[ModelListFind(&crash)].group, heading) == 0;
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

/* the first of a game's models under a heading; -1 if it has none there */
int ModelListFirst(const char *heading, int game) {
  int i;

  for (i=0;i<model_list_count;i++) {
    if (ModelListIsUnder(i, heading, game)) { return i; }
  }
  return -1;
}
