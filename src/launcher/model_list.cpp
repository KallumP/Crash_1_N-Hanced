#include <SDL2/SDL.h>
#include "model_list.h"

#define CRASH      "Crash"
#define CHARACTERS "Characters"
#define ENEMIES    "Enemies"
#define CRATES     "Crates"
#define PICKUPS    "Pickups"
#define CRASH_2    "Crash 2"
#define CRASH_3    "Crash 3"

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
  { CRASH_2,    "Crash",                  "Cr10V@c2:20",  CHARACTERS },
  { CRASH_2,    "Coco",                   "SW1EV@c2:28",  CHARACTERS },
  { CRASH_2,    "Cortex",                 "Co57V@c2:07",  CHARACTERS },
  { CRASH_2,    "N. Gin",                 "NI1sV@c2:1c",  CHARACTERS },
  { CRASH_2,    "N. Brio",                "BW1EV@c2:28",  CHARACTERS },
  { CRASH_2,    "Tiny Tiger",             "Tz23V@c2:03",  CHARACTERS },
  { CRASH_2,    "Ripper Roo",             "Ro66V@c2:06",  CHARACTERS },
  { CRASH_2,    "Komodo Joe",             "Kj18V@c2:08",  CHARACTERS },
  { CRASH_2,    "Komodo Moe",             "Km58V@c2:08",  CHARACTERS },
  { CRASH_2,    "Polar",                  "Be1tV@c2:17",  CHARACTERS },
  { CRASH_2,    "Angel Crash",            "CdA0V@c2:03",  CHARACTERS },
  { CRASH_2,    "Skeleton Crash",         "CdkoV@c2:0a",  CHARACTERS },
  { CRASH_2,    "Lumberjack",             "LJ1lV@c2:15",  ENEMIES },
  { CRASH_2,    "Welder",                 "We1aV@c2:0a",  ENEMIES },
  { CRASH_2,    "Digger",                 "AB10V@c2:17",  ENEMIES },
  { CRASH_2,    "Space lab assistant",    "SL1iV@c2:12",  ENEMIES },
  { CRASH_2,    "Gorilla",                "Go3fV@c2:0f",  ENEMIES },
  { CRASH_2,    "Monkey",                 "Mo1fV@c2:0f",  ENEMIES },
  { CRASH_2,    "Polar bear",             "Pa2nV@c2:17",  ENEMIES },
  { CRASH_2,    "Penguin",                "Pe2eV@c2:11",  ENEMIES },
  { CRASH_2,    "Seal",                   "Se1tV@c2:1d",  ENEMIES },
  { CRASH_2,    "Orca",                   "Or1tV@c2:1d",  ENEMIES },
  { CRASH_2,    "Porcupine",              "Po1eV@c2:0e",  ENEMIES },
  { CRASH_2,    "Armadillo",              "Ar3lV@c2:17",  ENEMIES },
  { CRASH_2,    "Turtle",                 "Tu1lV@c2:17",  ENEMIES },
  { CRASH_2,    "Spiked turtle",          "Ts1lV@c2:17",  ENEMIES },
  { CRASH_2,    "Lizard",                 "Ig1lV@c2:17",  ENEMIES },
  { CRASH_2,    "Frilled lizard",         "Lp3cV@c2:0c",  ENEMIES },
  { CRASH_2,    "Hippo",                  "Hp1pV@c2:19",  ENEMIES },
  { CRASH_2,    "Piranha",                "Pa1pV@c2:19",  ENEMIES },
  { CRASH_2,    "Crab",                   "Cr1FV@c2:29",  ENEMIES },
  { CRASH_2,    "Mouse",                  "Pb1cV@c2:0c",  ENEMIES },
  { CRASH_2,    "Horned rat",             "Ra1aV@c2:0a",  ENEMIES },
  { CRASH_2,    "Mole",                   "Sw2bV@c2:1e",  ENEMIES },
  { CRASH_2,    "Vulture",                "Di1bV@c2:1e",  ENEMIES },
  { CRASH_2,    "Bee",                    "Be1lV@c2:15",  ENEMIES },
  { CRASH_2,    "Butterfly",              "JuBbV@c2:1c",  ENEMIES },
  { CRASH_2,    "Venus flytrap",          "Ep1nV@c2:15",  ENEMIES },
  { CRASH_2,    "Walking robot",          "Rw1gV@c2:10",  ENEMIES },
  { CRASH_2,    "Robot bug",              "Sc1aV@c2:0a",  ENEMIES },
  { CRASH_2,    "Crate",                  "BN10V@c2:03",  CRATES },
  { CRASH_2,    "? crate",                "Bp10V@c2:02",  CRATES },
  { CRASH_2,    "Extra life crate",       "BL10V@c2:03",  CRATES },
  { CRASH_2,    "Aku Aku crate",          "BD10V@c2:03",  CRATES },
  { CRASH_2,    "Arrow crate",            "BS10V@c2:03",  CRATES },
  { CRASH_2,    "Bounce crate",           "BF10V@c2:03",  CRATES },
  { CRASH_2,    "Checkpoint crate",       "BC10V@c2:03",  CRATES },
  { CRASH_2,    "Reinforced crate",       "Bs10V@c2:03",  CRATES },
  { CRASH_2,    "TNT crate",              "BT10V@c2:03",  CRATES },
  { CRASH_2,    "Nitro crate",            "Bn10V@c2:03",  CRATES },
  { CRASH_2,    "Nitro ! crate",          "Ba10V@c2:03",  CRATES },
  { CRASH_2,    "Iron crate",             "BI10V@c2:03",  CRATES },
  { CRASH_2,    "Iron ! crate",           "BA10V@c2:03",  CRATES },
  { CRASH_2,    "Iron arrow crate",       "BS20V@c2:03",  CRATES },
  { CRASH_2,    "Outline crate",          "BG10V@c2:03",  CRATES },
  { CRASH_2,    "Aku Aku",                "WD10V@c2:02",  PICKUPS },
  { CRASH_2,    "Golden Aku Aku",         "WD30V@c2:02",  PICKUPS },
  { CRASH_2,    "Crystal",                "Cry2V@c2:02",  PICKUPS },
  { CRASH_3,    "Crash",                  "Cr10V@c3:1e",  CHARACTERS },
  { CRASH_3,    "Coco",                   "Si10V@c3:0a",  CHARACTERS },
  { CRASH_3,    "Fake Crash",             "FC10V@c3:0b",  CHARACTERS },
  { CRASH_3,    "Cortex",                 "Cs2FV@c3:29",  CHARACTERS },
  { CRASH_3,    "N. Tropy",               "Nn54V@c3:04",  CHARACTERS },
  { CRASH_3,    "N. Gin",                 "Ne55V@c3:05",  CHARACTERS },
  { CRASH_3,    "Dingodile",              "DS13V@c3:03",  CHARACTERS },
  { CRASH_3,    "Tiny Tiger",             "Tj76V@c3:06",  CHARACTERS },
  { CRASH_3,    "Uka Uka",                "UC17V@c3:07",  CHARACTERS },
  { CRASH_3,    "Pura",                   "Ti1aV@c3:0a",  CHARACTERS },
  { CRASH_3,    "Polar",                  "BR2EV@c3:28",  CHARACTERS },
  { CRASH_3,    "Baby T",                 "Dc8cV@c3:10",  CHARACTERS },
  { CRASH_3,    "Lab assistant",          "AB12V@c3:02",  ENEMIES },
  { CRASH_3,    "Wizard",                 "WA1fV@c3:0f",  ENEMIES },
  { CRASH_3,    "Knight",                 "Kn10V@c3:0b",  ENEMIES },
  { CRASH_3,    "Frog",                   "FrobV@c3:0b",  ENEMIES },
  { CRASH_3,    "Frog prince",            "Fd7bV@c3:0b",  ENEMIES },
  { CRASH_3,    "Goat",                   "Goa0V@c3:0b",  ENEMIES },
  { CRASH_3,    "Chicken",                "CRDbV@c3:0b",  ENEMIES },
  { CRASH_3,    "Guard",                  "Gu1aV@c3:0a",  ENEMIES },
  { CRASH_3,    "Bricklayer",             "StuaV@c3:0a",  ENEMIES },
  { CRASH_3,    "Water carrier",          "Wa10V@c3:11",  ENEMIES },
  { CRASH_3,    "Swordsman",              "Sw1mV@c3:1a",  ENEMIES },
  { CRASH_3,    "Scimitar guard",         "Gu3mV@c3:16",  ENEMIES },
  { CRASH_3,    "Club giant",             "GiabV@c3:1d",  ENEMIES },
  { CRASH_3,    "Vase carrier",           "VA1mV@c3:16",  ENEMIES },
  { CRASH_3,    "Vase monkey",            "VA4mV@c3:16",  ENEMIES },
  { CRASH_3,    "Scorpion",               "ScomV@c3:16",  ENEMIES },
  { CRASH_3,    "Egyptian lab assistant", "SA2iV@c3:12",  ENEMIES },
  { CRASH_3,    "Mummy",                  "Mu1AV@c3:24",  ENEMIES },
  { CRASH_3,    "Spiked mummy",           "Ga1AV@c3:24",  ENEMIES },
  { CRASH_3,    "Cobra",                  "Cb1AV@c3:24",  ENEMIES },
  { CRASH_3,    "Crocodile",              "CroAV@c3:24",  ENEMIES },
  { CRASH_3,    "Lion",                   "TS36V@c3:06",  ENEMIES },
  { CRASH_3,    "Triceratops",            "TctcV@c3:0c",  ENEMIES },
  { CRASH_3,    "Pterodactyl",            "Pt2CV@c3:26",  ENEMIES },
  { CRASH_3,    "Dinosaur egg",           "De3cV@c3:10",  ENEMIES },
  { CRASH_3,    "Shark",                  "Sh1eV@c3:0e",  ENEMIES },
  { CRASH_3,    "Eel",                    "Ee1eV@c3:0e",  ENEMIES },
  { CRASH_3,    "Pufferfish",             "Pu1eV@c3:0e",  ENEMIES },
  { CRASH_3,    "Butterfly",              "Bf2bV@c3:0b",  ENEMIES },
  { CRASH_3,    "Robot",                  "Me2rV@c3:23",  ENEMIES },
  { CRASH_3,    "Flying saucer",          "Uf1rV@c3:1b",  ENEMIES },
  { CRASH_3,    "Police car",             "Cp1kV@c3:14",  ENEMIES },
  { CRASH_3,    "Crate",                  "BN10V@c3:02",  CRATES },
  { CRASH_3,    "Arrow crate",            "BS10V@c3:0b",  CRATES },
  { CRASH_3,    "Checkpoint crate",       "BC10V@c3:02",  CRATES },
  { CRASH_3,    "Reinforced crate",       "Bs10V@c3:0a",  CRATES },
  { CRASH_3,    "Iron ! crate",           "BA10V@c3:0a",  CRATES },
  { CRASH_3,    "Iron checkpoint crate",  "Bo10V@c3:0c",  CRATES },
  { CRASH_3,    "Aku Aku",                "WD10V@c3:02",  PICKUPS },
  { CRASH_3,    "Crystal",                "Cry2V@c3:02",  PICKUPS },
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

/* the list's name for it, or else its code, written into code */
const char *ModelListName(const player_model *model, char code[STANDIN_VALUE_MAX]) {
  int idx;

  idx = ModelListFind(model);
  if (idx >= 0) { return model_list[idx].name; }
  StandInFormatModel(model, code);
  return code;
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

/* the kinds of a heading's models, each once, in the order they're first listed */
int ModelListKinds(const char *heading, const char *kinds[MODEL_LIST_KINDS_MAX]) {
  int i, count;

  count = 0;
  for (i=0;i<model_list_count && count<MODEL_LIST_KINDS_MAX;i++) {
    if (!model_list[i].kind || SDL_strcmp(model_list[i].group, heading) != 0) { continue; }
    if (HeadingIdx(model_list[i].kind, kinds, count) < 0)
      kinds[count++] = model_list[i].kind;
  }
  return count;
}

/* 0 if it's of none, or the list hasn't it */
const char *ModelListKindOf(const player_model *model) {
  int idx;

  idx = ModelListFind(model);
  return idx < 0 ? 0 : model_list[idx].kind;
}
