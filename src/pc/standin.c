#include <stdlib.h>
#include <string.h>
#include <SDL2/SDL.h>
#include "standin.h"

#define LEVEL_SEPARATOR '@'
#define SPRITE_SEPARATOR '#'
#define LEVEL_DIGITS_MAX 2

static int IsNameLetter(char c) {
  return SDL_isalnum(c) || c == '_' || c == '!';
}

static int IsEntryName(const char *name, size_t length, char suffix) {
  size_t i;

  if (length != STANDIN_NAME_LENGTH || name[length-1] != suffix) { return 0; }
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
  if (value == LID_TEST) { return 0; } /* a custom level's id: whichever one is loaded */
  *lid = value;
  return 1;
}

/* the digits from start to end: 0 to STANDIN_SPRITE_MAX */
static int ParseSprite(const char *start, const char *end, int *sprite) {
  const char *c;
  int value;

  if (start == end || end - start > 2) { return 0; }
  for (c=start, value=0;c<end;c++) {
    if (!SDL_isdigit(*c)) { return 0; }
    value = value*10 + (*c - '0');
  }
  *sprite = value;
  return 1;
}

/* an animation (BD10V), or an object's code and which of its animations (FruiC#0), up to end */
static int ParseName(const char *value, const char *end, int *sprite) {
  const char *hash;

  hash = memchr(value, SPRITE_SEPARATOR, end - value);
  if (!hash) {
    *sprite = STANDIN_NO_SPRITE;
    return IsEntryName(value, end - value, STANDIN_ANIM_SUFFIX);
  }
  return IsEntryName(value, hash - value, STANDIN_CODE_SUFFIX) && ParseSprite(hash + 1, end, sprite);
}

/* "crash", or a model or sprite and the level it's from: "BD10V@09", "FruiC#0@09"; returns 0 for anything else */
int StandInParseModel(const char *value, player_model *model) {
  const char *separator;
  uint32_t lid;
  int sprite;

  if (SDL_strcasecmp(value, "crash") == 0) {
    model->anim[0] = 0;
    model->lid = 0;
    model->sprite = STANDIN_NO_SPRITE;
    return 1;
  }
  separator = strchr(value, LEVEL_SEPARATOR);
  if (!separator || !ParseName(value, separator, &sprite) || !ParseLevel(separator + 1, &lid)) { return 0; }
  memcpy(model->anim, value, STANDIN_NAME_LENGTH);
  model->anim[STANDIN_NAME_LENGTH] = 0;
  model->lid = lid;
  model->sprite = sprite;
  return 1;
}

/* the setting's value, as StandInParseModel reads it */
void StandInFormatModel(const player_model *model, char value[STANDIN_VALUE_MAX]) {
  if (StandInIsCrash(model))
    SDL_snprintf(value, STANDIN_VALUE_MAX, "crash");
  else if (StandInIsSprite(model))
    SDL_snprintf(value, STANDIN_VALUE_MAX, "%s%c%d%c%02x", model->anim, SPRITE_SEPARATOR, model->sprite,
      LEVEL_SEPARATOR, model->lid);
  else
    SDL_snprintf(value, STANDIN_VALUE_MAX, "%s%c%02x", model->anim, LEVEL_SEPARATOR, model->lid);
}

/* on the hog levels crash and his hog are one model, which a player's would take the place of, hog and all */
int StandInLevelShowsModels(uint32_t lid) {
  return lid != LID_HOGWILD && lid != LID_WHOLEHOG;
}

int StandInIsSprite(const player_model *model) {
  return !StandInIsCrash(model) && model->sprite != STANDIN_NO_SPRITE;
}

int StandInModelsEqual(const player_model *a, const player_model *b) {
  return SDL_strcmp(a->anim, b->anim) == 0 && a->lid == b->lid && a->sprite == b->sprite;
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

#define AXES 3
#define MODEL_ITEMS 2 /* its header, then its polygons */

typedef struct {
  int axis;
  uint8_t open;     /* the side with no polygons */
  uint8_t covered;  /* and the side opposite, with some */
} box_side;

static const svtx_vertex *VertexAt(const svtx_frame *frame, uint16_t offset) {
  if (offset / sizeof(svtx_vertex) >= frame->length) { return 0; }
  return &frame->vertices[offset / sizeof(svtx_vertex)];
}

static uint8_t Coord(const svtx_vertex *v, int axis) {
  if (axis == 0) { return v->x; }
  if (axis == 1) { return v->y; }
  return v->z;
}

static int VertexOnSide(const svtx_frame *frame, uint16_t offset, int axis, uint8_t side) {
  const svtx_vertex *v;

  v = VertexAt(frame, offset);
  return v && Coord(v, axis) == side;
}

static int PolyOnSide(const tgeo_polygon *poly, const svtx_frame *frame, int axis, uint8_t side) {
  return VertexOnSide(frame, poly->a_idx, axis, side) && VertexOnSide(frame, poly->b_idx, axis, side)
    && VertexOnSide(frame, poly->c_idx, axis, side);
}

static uint32_t PolysOnSide(const tgeo_polygon *polys, uint32_t count, const svtx_frame *frame, int axis, uint8_t side) {
  uint32_t i, on;

  for (i=0, on=0;i<count;i++)
    on += PolyOnSide(&polys[i], frame, axis, side);
  return on;
}

static void Extent(const svtx_frame *frame, int axis, uint8_t *lo, uint8_t *hi) {
  uint32_t i;

  *lo = 255;
  *hi = 0;
  for (i=0;i<frame->length;i++) {
    if (Coord(&frame->vertices[i], axis) < *lo) { *lo = Coord(&frame->vertices[i], axis); }
    if (Coord(&frame->vertices[i], axis) > *hi) { *hi = Coord(&frame->vertices[i], axis); }
  }
}

/* a side of the model's box with no polygons, its opposite with some; 0 if there's none */
static int OpenSide(const tgeo_polygon *polys, uint32_t count, const svtx_frame *frame, box_side *side) {
  uint8_t lo, hi;
  int axis;

  for (axis=0;axis<AXES;axis++) {
    Extent(frame, axis, &lo, &hi);
    if (lo == hi) { continue; }
    side->axis = axis;
    side->open = lo;
    side->covered = hi;
    if (!PolysOnSide(polys, count, frame, axis, lo) && PolysOnSide(polys, count, frame, axis, hi)) { return 1; }
    side->open = hi;
    side->covered = lo;
    if (!PolysOnSide(polys, count, frame, axis, hi) && PolysOnSide(polys, count, frame, axis, lo)) { return 1; }
  }
  return 0;
}

static int SameButOnAxis(const svtx_vertex *a, const svtx_vertex *b, int axis, uint8_t on) {
  int i;

  for (i=0;i<AXES;i++) {
    if (Coord(b, i) != (i == axis ? on : Coord(a, i))) { return 0; }
  }
  return 1;
}

/* the vertex across the box from the one at offset, on the open side */
static int Mirrored(const svtx_frame *frame, uint16_t offset, const box_side *side, uint16_t *mirrored) {
  const svtx_vertex *v;
  uint32_t i;

  v = VertexAt(frame, offset);
  for (i=0;i<frame->length;i++) {
    if (SameButOnAxis(v, &frame->vertices[i], side->axis, side->open)) {
      *mirrored = i * sizeof(svtx_vertex);
      return 1;
    }
  }
  return 0;
}

static int MirrorPoly(const tgeo_polygon *poly, const svtx_frame *frame, const box_side *side, tgeo_polygon *mirror) {
  *mirror = *poly;
  return Mirrored(frame, poly->a_idx, side, &mirror->a_idx) && Mirrored(frame, poly->b_idx, side, &mirror->b_idx)
    && Mirrored(frame, poly->c_idx, side, &mirror->c_idx);
}

static size_t EntrySize(const entry *en) {
  return en->item_offsets[en->item_count];
}

/*
 * a model the camera only ever sees from some sides can have none on the others (a box has no
 * back), so the side opposite one it has is given that one's polygons, mirrored onto it.
 * returns a new model, its items still offsets, or 0 if it has no open side
 */
entry *StandInClosedModel(entry *model, const svtx_frame *frame) {
  tgeo_header *header;
  tgeo_polygon *polys, *added;
  box_side side;
  entry *closed;
  uint32_t i, count, extra;

  if (model->item_count != MODEL_ITEMS) { return 0; }
  header = (tgeo_header*)((uint8_t*)model + model->item_offsets[0]);
  polys = (tgeo_polygon*)((uint8_t*)model + model->item_offsets[1]);
  count = header->poly_count;
  if (!OpenSide(polys, count, frame, &side)) { return 0; }
  closed = (entry*)malloc(EntrySize(model) + PolysOnSide(polys, count, frame, side.axis, side.covered)*sizeof(tgeo_polygon));
  if (!closed) { return 0; }
  memcpy(closed, model, EntrySize(model));
  added = (tgeo_polygon*)((uint8_t*)closed + model->item_offsets[2]);
  for (i=0, extra=0;i<count;i++) {
    if (PolyOnSide(&polys[i], frame, side.axis, side.covered) && MirrorPoly(&polys[i], frame, &side, &added[extra]))
      extra++;
  }
  ((tgeo_header*)((uint8_t*)closed + closed->item_offsets[0]))->poly_count += extra;
  closed->item_offsets[2] += extra*sizeof(tgeo_polygon);
  return closed;
}

static int Named(const eid_t *names, int count, eid_t name) {
  int i;

  for (i=0;i<count;i++) {
    if (names[i] == name) { return 1; }
  }
  return 0;
}

/* how many there are, each once; -1 for more than a model can borrow */
int StandInMissingPages(tgeo_header *header, standin_probe probe, eid_t missing[STANDIN_PAGES_MAX]) {
  tgeo_texinfo *info;
  uint32_t *at, word;
  int count;

  count = 0;
  EACH_INFO(header, at, word) {
    info = (tgeo_texinfo*)at;
    if (!NamesItsPage(info) || probe(info->tpage) || Named(missing, count, info->tpage)) { continue; }
    if (count == STANDIN_PAGES_MAX) { return -1; }
    missing[count++] = info->tpage;
  }
  return count;
}

#define NO_SIZE 0

/* how long an animation is; NO_SIZE for one of a kind whose length isn't known (fonts, text) */
static size_t AnimSize(const gool_anim *anim, size_t room) {
  if (anim->type == GOOL_ANIM_TYPE_VTX) { return sizeof(gool_vertex_anim); }
  if (anim->type == GOOL_ANIM_TYPE_SPRITE) { return sizeof(gool_sprite_anim) + anim->length*sizeof(texinfo2); }
  if (anim->type == GOOL_ANIM_TYPE_FRAG && room >= sizeof(gool_frag_anim))
    return sizeof(gool_frag_anim) + anim->length*anim->r.frag_count*sizeof(gool_frag);
  return NO_SIZE;
}

/* the object's idx'th animation, walking those before it; 0 if it isn't a sprite or can't be reached */
gool_sprite_anim *StandInSpriteAnim(uint8_t *anims, size_t size, int idx) {
  gool_anim *anim;
  size_t at, length;
  int i;

  for (i=0, at=0;at+sizeof(gool_anim_header)<=size;i++, at+=length) {
    anim = (gool_anim*)&anims[at];
    length = AnimSize(anim, size - at);
    if (length == NO_SIZE || at + length > size) { return 0; }
    if (i == idx) { return anim->type == GOOL_ANIM_TYPE_SPRITE && anim->length > 0 ? &anim->s : 0; }
  }
  return 0;
}

static uint8_t LowestY(const svtx_frame *frame) {
  uint32_t i;
  uint8_t lowest;

  lowest = 255;
  for (i=0;i<frame->length;i++) {
    if (frame->vertices[i].y < lowest) { lowest = frame->vertices[i].y; }
  }
  return lowest;
}

/* to the nearest, below zero too */
static int64_t RoundedDiv(int64_t a, int64_t b) {
  if ((a < 0) != (b < 0)) { return -((-a + b/2) / b); }
  return (a + b/2) / b;
}

/*
 * the frame height that puts the model's lowest point where crash's feet are as he stands: a
 * vertex is (frame y - 128 + its y) units up, each unit its model's scale. not his lowest point
 * frame by frame, which moves a lot as he runs
 */
int32_t StandInFloorY(const svtx_frame *model, int32_t model_scale) {
  if (!model_scale || !model->length) { return model->y; }
  return (int32_t)RoundedDiv((int64_t)STANDIN_CRASH_FEET_Y * STANDIN_CRASH_SCALE, model_scale) + 128 - LowestY(model);
}

/* frame's height, lifted if it would go lower than the standing pose's feet */
int32_t StandInAboveFloorY(const svtx_frame *frame, const svtx_frame *standing) {
  int32_t feet, lowest;

  feet = standing->y + LowestY(standing);
  lowest = frame->y + LowestY(frame);
  return lowest < feet ? frame->y + feet - lowest : frame->y;
}

/* characters whose frames are each kept above the floor: ripper roo's idle stretches his feet 70 below where it
   starts. not every character: koala kong's run swings an arm below his feet, so lifting it bobbed him */
static const char *kept_above_floor[] = {
  "RS1nG",
  "Na1iG", /* the shield native's walk dips 9 */
  "SlimG", /* the gunman: raising his guns sits him 23 lower */
  "Cr19G", /* the crab: raising its claws sits it 39 lower */
  "Tu19G", /* the turtle: its flip dips 15 lower */
  "Mo1fG", /* the monkey: its hop dips 46 lower */
};

/* models floating above the floor (or sunk, below 0), by a percentage of crash's height: aku aku by crash's head,
   the fliers, and the pickups, as they float in the levels */
typedef struct {
  const char *model;
  int percent;
} model_float;

static const model_float model_floats[] = {
  { "WD10G", 55 },
  { "JuB9G", 60 }, /* the butterfly */
  { "Ba1sG", 40 }, { "Ba1wG", 40 }, /* the bats */
  { "Gc10G", 40 }, { "Ge10G", 40 }, { "Ge20G", 40 }, { "Ge30G", 40 }, { "Ge40G", 40 }, { "Ge50G", 40 },
  { "Ge60G", 40 }, { "Gk10G", 40 }, /* the gems and the key */
  { "PRE1G", 50 }, /* the spiked robot, which bobs too */
  { "KS1xG", -10 }, /* koala kong, sunk: by his standing pose alone, his feet stopped above crash's shadow */
};

/* models bobbing up and down as they float, by a percentage of crash's height */
static const model_float model_bobs[] = {
  { "PRE1G", 8 }, /* the spiked robot */
  { "WD10G", 8 }, /* aku aku */
};

/* sprites floating above the floor, by object, the same way */
static const model_float sprite_floats[] = {
  { "FruiC", 60 }, /* the fruit, the extra life and the tokens: drawn about their middle, half in the floor */
};

/* how far a sprite floats above the floor, in world units (STANDIN_WORLD_UNIT of them to a unit of a model at scale 1) */
int32_t StandInSpriteFloatY(const char *code) {
  size_t i;

  for (i=0;i<sizeof(sprite_floats)/sizeof(sprite_floats[0]);i++) {
    if (SDL_strcmp(sprite_floats[i].model, code) == 0) {
      return (int32_t)RoundedDiv((int64_t)STANDIN_CRASH_HEIGHT * STANDIN_CRASH_SCALE * sprite_floats[i].percent, 100LL * STANDIN_WORLD_UNIT);
    }
  }
  return 0;
}

/* models turning round, tumbling end over end and rolling as they're drawn: the camera robot, as its object turns it in its
   levels */
static const char *spinning[] = { "Psr5G" };

static uint32_t TurnedBy(uint32_t frame, int32_t part, uint32_t frames) {
  uint64_t parts;

  parts = (uint64_t)(frame % frames) * STANDIN_PART_ONE + part;
  return (uint32_t)(parts * 4 * STANDIN_QUARTER_TURN / ((uint64_t)frames * STANDIN_PART_ONE));
}

int StandInSpins(const char *model) {
  size_t i;

  for (i=0;i<sizeof(spinning)/sizeof(spinning[0]);i++) {
    if (SDL_strcmp(spinning[i], model) == 0) { return 1; }
  }
  return 0;
}

/* how far round, over and side over side a model is turned frame frames in */
standin_spin StandInSpin(const char *model, uint32_t frame, int32_t part) {
  standin_spin spin;

  spin.round = spin.over = spin.roll = 0;
  if (!StandInSpins(model)) { return spin; }
  spin.round = TurnedBy(frame, part, STANDIN_SPIN_FRAMES);
  spin.over = TurnedBy(frame, part, STANDIN_TUMBLE_FRAMES);
  spin.roll = TurnedBy(frame, part, STANDIN_ROLL_FRAMES);
  return spin;
}

static void Absolute(const svtx_frame *frame, int idx, int32_t at[3]);

/* the height of the middle of a pose, from its lowest point to its highest */
int32_t StandInMiddleY(const svtx_frame *pose) {
  int32_t at[3], low, high;
  int v;

  if (!pose->length) { return pose->y; }
  low = INT32_MAX;
  high = INT32_MIN;
  for (v=0;v<(int)pose->length;v++) {
    Absolute(pose, v, at);
    low = SDL_min(low, at[1]);
    high = SDL_max(high, at[1]);
  }
  return (low + high) / 2;
}

/* how far a spinning model, turning about its middle, is lifted when drawn, in world units: clear of the floor by
   half its height (half_height of its units at model_scale), and floating 30% of crash's height above it */
int32_t StandInSpinLiftY(int32_t half_height, int32_t model_scale) {
  return half_height * model_scale / STANDIN_WORLD_UNIT
    + STANDIN_CRASH_HEIGHT * STANDIN_CRASH_SCALE * 30 / (100 * STANDIN_WORLD_UNIT);
}

/* how far a model is bobbed up (or down) frame frames in, in world units */
int32_t StandInBobY(const char *model, uint32_t frame, int32_t part) {
  double height, through;
  size_t i;

  for (i=0;i<sizeof(model_bobs)/sizeof(model_bobs[0]);i++) {
    if (SDL_strcmp(model_bobs[i].model, model) != 0) { continue; }
    height = (double)STANDIN_CRASH_HEIGHT * STANDIN_CRASH_SCALE * model_bobs[i].percent / (100.0 * STANDIN_WORLD_UNIT);
    through = ((frame % STANDIN_BOB_FRAMES) + (double)part / STANDIN_PART_ONE) / STANDIN_BOB_FRAMES;
    return (int32_t)SDL_floor(height * SDL_sin(2 * 3.14159265358979323846 * through) + 0.5);
  }
  return 0;
}

/* how far a model floats above the floor, in its units at model_scale */
int32_t StandInFloatY(const char *model, int32_t model_scale) {
  size_t i;

  for (i=0;i<sizeof(model_floats)/sizeof(model_floats[0]);i++) {
    if (SDL_strcmp(model_floats[i].model, model) == 0) {
      return (int32_t)RoundedDiv((int64_t)STANDIN_CRASH_HEIGHT * STANDIN_CRASH_SCALE * model_floats[i].percent, 100LL * model_scale);
    }
  }
  return 0;
}

/* models drawn to one side of their middle: the spit roast hog turns on a spit off to its side */
static const char *centred[] = { "NS1hG" };

/* how far to move a listed model across (dx) and along (dz) to put its standing pose's middle over crash; 0 for one
   that isn't listed */
int StandInCentreShift(const char *model, const svtx_frame *pose, int32_t *dx, int32_t *dz) {
  int32_t at[3], low[2], high[2];
  size_t i;
  int v, listed;

  for (listed=0, i=0;i<sizeof(centred)/sizeof(centred[0]);i++)
    listed = listed || SDL_strcmp(centred[i], model) == 0;
  if (!listed || !pose->length) { return 0; }
  low[0] = low[1] = INT32_MAX;
  high[0] = high[1] = INT32_MIN;
  for (v=0;v<(int)pose->length;v++) {
    Absolute(pose, v, at);
    low[0] = SDL_min(low[0], at[0]); high[0] = SDL_max(high[0], at[0]);
    low[1] = SDL_min(low[1], at[2]); high[1] = SDL_max(high[1], at[2]);
  }
  *dx = -(low[0] + high[0]) / 2;
  *dz = -(low[1] + high[1]) / 2;
  return 1;
}

int StandInKeptAboveFloor(const char *model) {
  size_t i;

  for (i=0;i<sizeof(kept_above_floor)/sizeof(kept_above_floor[0]);i++) {
    if (!strcmp(kept_above_floor[i], model)) { return 1; }
  }
  return 0;
}

#define TEXTURE_PAGE_TYPE 1

int StandInIsAnim(const entry *en) {
  return en->magic == MAGIC_ENTRY && en->item_count > 0
    && (en->type == STANDIN_ANIM_TYPE || en->type == STANDIN_COLOURED_ANIM_TYPE);
}

/* whether the animation at offset in the page draws its first frame with model */
static int DrawsWith(const page *pg, uint32_t offset, eid_t model) {
  const entry *en;
  uint32_t frame_at;

  if (offset + sizeof(entry) + sizeof(uint32_t) > PAGE_SIZE) { return 0; }
  en = (const entry*)((const uint8_t*)pg + offset);
  if (!StandInIsAnim(en)) { return 0; }
  frame_at = offset + en->item_offsets[0];
  if (frame_at + sizeof(svtx_frame) > PAGE_SIZE) { return 0; }
  return ((const svtx_frame*)((const uint8_t*)pg + frame_at))->tgeo == model;
}

/* the animations in a level's pages drawn with model, in the order found, up to most */
int StandInModelAnims(uint8_t *pages, size_t size, eid_t model, eid_t *anims, int most) {
  const page *pg;
  size_t at;
  uint32_t i;
  int count;

  count = 0;
  for (at=0;at+PAGE_SIZE<=size;at+=PAGE_SIZE) {
    pg = (const page*)&pages[at];
    if (pg->magic != MAGIC_PAGE || pg->type == TEXTURE_PAGE_TYPE) { continue; }
    for (i=0;i<pg->entry_count && i<PAGE_ENTRIES_MAX && count<most;i++) {
      if (DrawsWith(pg, pg->entry_offsets[i], model))
        anims[count++] = ((const entry*)((const uint8_t*)pg + pg->entry_offsets[i]))->eid;
    }
  }
  return count;
}

typedef struct {
  const char *prefix; /* of the animation's name */
  int move;
} crash_move;

/*
 * his animations by name, as replays show them: WiS (standing), WiI (looking round at the start),
 * WiFrV (a fidget), WiC0V (landing) and Ww10V (warping in) are idle, as is anything not here
 */
static const crash_move crash_moves[] = {
  { "WiWaV", STANDIN_MOVE_RUN },
  { "WiJuV", STANDIN_MOVE_JUMP },
  { "WiJSV", STANDIN_MOVE_JUMP },
  { "WiF1V", STANDIN_MOVE_FALL },
  { "WiF2V", STANDIN_MOVE_FALL },
  { "WiBlV", STANDIN_MOVE_SPIN },
  { "WiGSV", STANDIN_MOVE_SPIN }, /* a spin's end */
  { "WiK",   STANDIN_MOVE_DEATH }, /* killed */
  { "WiD",   STANDIN_MOVE_DEATH },
  { "WF",    STANDIN_MOVE_DEATH }, /* his deaths drawn with other models: burnt, drowned and so on */
  { "WT",    STANDIN_MOVE_DEATH },
  { "WW",    STANDIN_MOVE_DEATH },
  { "WS",    STANDIN_MOVE_DEATH },
};

int StandInCrashMove(const char *crash_anim) {
  size_t i;

  for (i=0;i<sizeof(crash_moves)/sizeof(crash_moves[0]);i++) {
    if (SDL_strncmp(crash_anim, crash_moves[i].prefix, strlen(crash_moves[i].prefix)) == 0) { return crash_moves[i].move; }
  }
  return STANDIN_MOVE_IDLE;
}

typedef struct {
  const char *model;
  const char *anims[STANDIN_MOVE_COUNT][STANDIN_RUN_MAX]; /* idle, run, jump, fall, spin, death: each played in turn */
} character_moves;

/* each picked by eye, playing a model's animations in turn */
static const character_moves characters[] = {
  { "Pin1G", { /* pinstripe */
    { "PiG3V" }, { "PiG2V" }, { "PiF2V" }, { "PiF2V" }, { "PiG3V" }, { "PiF2V" } } },
  { "KS1xG", { /* koala kong */
    { "KS1xV", "KS2xV", "KS3xV", "KS4xV", "KS5xV", "KS6xV", "KS7xV", "KS8xV" }, /* his fight's opening */
    { "KH1xV" }, { "KS3xV" }, { "KS3xV" }, { "KS6xV" }, { "KS3xV" } } },
  /* papu papu: his fight's staff slams (not ChA1V, their lead-in from rest: ChA3V ends where it does, so the loop
     replayed it), then his walk and spin from his other models; still otherwise */
  /* ripper roo: he stretches up tall, hops along and spins */
  { "RS1nG", { { "RS1nV" }, { "RS2nV" }, { 0 }, { 0 }, { "RS3nV" } } },
  /* tawna, in the bonus rounds: she stands in her most upright pose, and walks with a walk built from it */
  { "Ta1BG", { { "Ta1BV:12-12" }, { "TaWkV" } } },
  /* tawna and crash, the ending: he stands still holding her, and his legs walk with a walk built from the pose */
  { "Ta1VG", { { "Ta1VV:0-0" }, { "TcWkV" } } },
  /* the native with a shield: he walks behind it, and swings it aside to spin */
  { "Na1iG", { { "Na1iV:0-0" }, { "Na1iV" }, { 0 }, { 0 }, { "Na2iV" } } },
  /* the spit roast hog, turned over a fire behind a hut: it turns, standing and running */
  { "NS1hG", { { "NS1hV", "NS2hV" }, { "NS1hV", "NS2hV" } } },
  /* the lab assistant: he stands, walks, and looks around, arms out, to spin (from his other model, of his mesh) */
  { "Ls1FG", { { "LW3FV" }, { "LW1FV" }, { 0 }, { 0 }, { "LW2FV" } } },
  /* stormy ascent's lab assistant: he juggles his test tubes, standing and running, and throws one to spin */
  { "LW1EG", { { "LW2EV" }, { "LW2EV" }, { 0 }, { 0 }, { "LW1EV" } } },
  /* the toxic waste worker, a torso (he throws barrels from behind a wall): he holds a barrel in front of him, still,
     whatever crash does (his throw, as he lifts it, most upright) */
  { "Fat1G", { { "FaS2V:15-15" }, { "FaS2V:15-15" }, { "FaS2V:15-15" }, { "FaS2V:15-15" },
    { "FaS2V:15-15" }, { "FaS2V:15-15" } } },
  /* the gunman, a robe without legs: he twirls his guns, standing and gliding, and raises them to spin */
  { "SlimG", { { "SliSV" }, { "SliSV" }, { 0 }, { 0 }, { "SliLV" } } },
  /* the crab: it scuttles, and raises its claws to spin */
  { "Cr19G", { { "Cr19V" }, { "Cr19V" }, { 0 }, { 0 }, { "Cr29V:0-0" } } },
  /* the turtle: it walks, pulls into its shell to jump, pushes out its spikes to spin, and flips over (on its shell
     model) to die */
  { "Tu19G", { { "Tu19V" }, { "Tu19V" }, { "Tu29V:3-3" }, { "Tu29V:3-3" }, { "Tu29V" }, { "Tu59V" } } },
  /* the monkey: it knuckles about, hops to jump, and flings its arms out to spin */
  { "Mo1fG", { { "Mo2fV" }, { "Mo2fV" }, { "Mo1fV" }, { 0 }, { "Mo3fV" } } },
  /* the warthog: it gallops, and rears up to spin */
  { "WartG", { { "WarRV:0-0" }, { "WarRV" }, { 0 }, { 0 }, { "WarHV" } } },
  /* the lizard: it crouches, scuttles with its leap's frames on the ground (forward and back, without a seam), and
     leaps to jump, its jump the leap's time in the air */
  { "LizgG", { { "LizgV:0-0" }, { "LizgV:40-52", "LizgV:0-8", "LizgV:8-0", "LizgV:52-40" }, { "LizgV:10-30" } } },
  /* the spider: it wiggles its legs, standing and walking */
  { "Sp1sG", { { "Sp1sV" }, { "Sp1sV" } } },
  /* the venus flytrap: it sways, standing and gliding, and lunges to bite to spin */
  { "JuPcG", { { "JuPcV" }, { "JuPcV" }, { 0 }, { 0 }, { "JupcV" } } },
  /* the butterfly: it flaps, standing and flying along */
  { "JuB9G", { { "JuB9V" }, { "JuB9V" } } },
  /* the bats: they flap, standing and flying along */
  { "Ba1sG", { { "Ba1sV" }, { "Ba1sV" } } },
  { "Ba1wG", { { "Ba1wV" }, { "Ba1wV" } } },
  /* the iguana: it walks, standing and running */
  { "Ig1wG", { { "Ig1wV" }, { "Ig1wV" } } },
  /* the robots: the spiked one turns its spikes, the other plays its loop, standing and moving */
  { "PRE1G", { { "PREAV" }, { "PREAV" } } },
  { "PRS1G", { { "PRSSV" }, { "PRSSV" } } },
  { "Psr5G", { { "Psr5V" }, { "Psr5V" } } }, /* the camera robot */
  /* the river plant: it sways open, standing and moving, and snaps shut and opens to spin */
  { "RV1fG", { { "RV1fV" }, { "RV1fV" }, { 0 }, { 0 }, { "RV2fV", "RV4fV" } } },
  /* crates: each loops its own animation whatever crash does (the bounce, arrow and iron ! ones; the tnt crate's
     countdown, a model a number: 3, 2, 1) */
  { "BT10G", { { "BT10V", "BT40V", "BT30V", "BT20V" }, { "BT10V", "BT40V", "BT30V", "BT20V" },
    { "BT10V", "BT40V", "BT30V", "BT20V" }, { "BT10V", "BT40V", "BT30V", "BT20V" },
    { "BT10V", "BT40V", "BT30V", "BT20V" }, { "BT10V", "BT40V", "BT30V", "BT20V" } } },
  { "BF10G", { { "BF10V" }, { "BF10V" }, { "BF10V" }, { "BF10V" }, { "BF10V" }, { "BF10V" } } },
  { "BS10G", { { "BS10V" }, { "BS10V" }, { "BS10V" }, { "BS10V" }, { "BS10V" }, { "BS10V" } } },
  { "BA10G", { { "BA10V" }, { "BA10V" }, { "BA10V" }, { "BA10V" }, { "BA10V" }, { "BA10V" } } },
  { "Che1G", {
    { "ChA2V", "ChA4V", "ChA3V" }, { "ChI5V" }, { 0 }, { 0 }, { "ChH3V" } } },
  { "BM1rG", { /* mutant n. brio: he runs; otherwise he stands upright (BM8rV's start: the others bend him over) */
    { "BM8rV:0-0" }, { "BM7rV" }, { "BM8rV:0-0" }, { "BM8rV:0-0" }, { "BM8rV:0-0" }, { "BM8rV:0-0" } } },
  { "BS1rG", { /* n. brio: his idle is his fight's opening; his other moves are still */
    { "BP1rV", "BP2rV", "BL1rV", "BL2rV", "BL3rV" } } },
  /* cortex, in his bonus rounds: his other animations didn't look right. his rise forward then back, as
     no cut of CS1BV loops without a drop: its fall stops above frame 0 */
  { "CS1BG", {
    { "CS1BV:0-10", "CS1BV:10-0" }, { "CS1BV:0-10", "CS1BV:10-0" }, { "CS1BV:0-10", "CS1BV:10-0" },
    { "CS1BV:0-10", "CS1BV:10-0" }, { "CS1BV:0-10", "CS1BV:10-0" }, { "CS1BV:0-10", "CS1BV:10-0" } } },
};

/* the character's step'th animation for a move of crash's; 0 past the last, or for a model with no table */
const char *StandInCharacterAnim(const char *model, int move, int step) {
  size_t i;

  if (move < 0 || move >= STANDIN_MOVE_COUNT || step < 0 || step >= STANDIN_RUN_MAX) { return 0; }
  for (i=0;i<sizeof(characters)/sizeof(characters[0]);i++) {
    if (SDL_strcmp(characters[i].model, model) == 0) { return characters[i].anims[move][step]; }
  }
  return 0;
}

static int RunFrames(const int *counts, int run_length) {
  int i, total;

  for (i=0, total=0;i<run_length;i++)
    total += counts[i];
  return total;
}

/*
 * the frame of its run of animations a move is at, and which animation of the run (step): as far
 * through the run as crash is through his animation; an idle plays on its own clock, a frame each
 * game frame, each animation in turn and round again, as crash stands on one held frame
 */
int StandInMoveFrame(int move, int crash_frame, int crash_count, const int *counts, int run_length,
  uint32_t frames, int *step) {
  int total, at;

  *step = 0;
  total = RunFrames(counts, run_length);
  if (crash_count <= 0 || total <= 0) { return 0; }
  at = move == STANDIN_MOVE_IDLE ? (int)(frames % total) : (crash_frame * total) / crash_count;
  while (*step < run_length - 1 && at >= counts[*step])
    at -= counts[(*step)++];
  return at;
}

typedef struct {
  const char *model;
  int percent;
} model_size;

/* models too big beside crash as they are */
static const model_size model_sizes[] = {
  { "KS1xG", 55 }, /* koala kong, a boss: 3.8 times crash's height */
  { "BM1rG", 60 }, /* mutant n. brio: 2.5 times crash's height */
  { "Pin1G", 70 }, /* pinstripe: 1.8 times crash's height */
  { "CS1BG", 85 }, /* cortex, in his bonus rounds: his head and hover pod */
  { "Che1G", 70 }, /* papu papu: 1.8 times crash's height, and broad */
  { "Ta1VG", 65 }, /* tawna and crash, the ending: 1.55 times crash's height, so crash at his own */
  { "Na1iG", 90 }, /* the native with a shield: 1.33 times crash's height */
  { "NS1hG", 50 }, /* the spit roast hog: 2.2 times crash's height */
  { "LW1EG", 80 }, /* stormy ascent's lab assistant: 1.6 times crash's height */
  { "Ls1FG", 80 }, /* the lab assistant: 1.6 times crash's height */
  { "Fat1G", 70 }, /* the toxic waste worker: 1.4 times crash's height, and broad */
  { "SlimG", 80 }, /* the gunman: 1.56 times crash's height */
  { "JuB9G", 300 }, /* the butterfly: 0.17 times crash's height */
  { "GD15G", 40 }, /* the dog (cut from the game): at its own size, bigger than crash */
  { "RS1nG", 70 }, /* ripper roo: 1.7 times crash's height, stretched up */
  { "Ta1BG", 80 }, /* tawna, in the bonus rounds: 1.6 times crash's height */
};

/* models whose animations play slower than a frame each game frame: game frames to each of their frames */
static const model_size model_paces[] = {
  { "BT10G", 30 }, /* the tnt crate: its countdown, a number a second as in the game */
  { "JuB9G", 2 }, /* the butterfly: a flap every 16 frames, not a blur */
};

/* game frames to each frame of a model's animations */
int StandInModelPace(const char *model) {
  size_t i;

  for (i=0;i<sizeof(model_paces)/sizeof(model_paces[0]);i++) {
    if (SDL_strcmp(model_paces[i].model, model) == 0) { return model_paces[i].percent; }
  }
  return 1;
}

/* models of a chosen one's mesh drawn with their own anyway, for their textures: the tnt crate's numbers */
static const char *own_models[] = { "BT20G", "BT30G", "BT40G" };

/* whether a model's animations are drawn with it, not retargeted onto the chosen model's mesh */
int StandInDrawnWithOwnModel(const char *model) {
  size_t i;

  for (i=0;i<sizeof(own_models)/sizeof(own_models[0]);i++) {
    if (SDL_strcmp(own_models[i], model) == 0) { return 1; }
  }
  return 0;
}

/* the size a model is drawn at, as a percentage of its own */
int StandInModelSize(const char *model) {
  size_t i;

  for (i=0;i<sizeof(model_sizes)/sizeof(model_sizes[0]);i++) {
    if (SDL_strcmp(model_sizes[i].model, model) == 0) { return model_sizes[i].percent; }
  }
  return 100;
}

typedef struct {
  const char *model;
  uint32_t turn;
} model_turn;

/* models that face the side as they are */
static const model_turn model_turns[] = {
  { "CS1BG", STANDIN_QUARTER_TURN }, /* cortex, in his bonus rounds */
  { "Ta1BG", 3*STANDIN_QUARTER_TURN }, /* tawna, in the bonus rounds */
  { "Ta1VG", 3*STANDIN_QUARTER_TURN }, /* tawna and crash, the ending */
};

/* how far round a model is turned to face the way crash does */
uint32_t StandInModelTurn(const char *model) {
  size_t i;

  for (i=0;i<sizeof(model_turns)/sizeof(model_turns[0]);i++) {
    if (SDL_strcmp(model_turns[i].model, model) == 0) { return model_turns[i].turn; }
  }
  return 0;
}

#define FRAMES_SEPARATOR ':'

/* a move's animation: its name, then the frames it plays if not all, "CS1BV:0-20" */
void StandInAnimName(const char *anim, char name[STANDIN_NAME_LENGTH+1]) {
  SDL_strlcpy(name, anim, STANDIN_NAME_LENGTH+1);
}

/* how many of its count of frames it plays, from first, each step on (1) or back (-1); all of them if it doesn't say */
int StandInAnimFrames(const char *anim, int count, int *first, int *step) {
  const char *frames;
  int last;

  *step = 1;
  *first = 0;
  frames = strchr(anim, FRAMES_SEPARATOR);
  if (!frames || SDL_sscanf(frames + 1, "%d-%d", first, &last) != 2 || *first < 0 || *first >= count || last < 0) {
    *first = 0;
    return count;
  }
  if (last >= count) { last = count - 1; }
  if (last < *first) {
    *step = -1;
    return *first - last + 1;
  }
  return last - *first + 1;
}

static int SameRun(const char *model, int a, int b) {
  const char *anim_a, *anim_b;
  int step;

  for (step=0;step<STANDIN_RUN_MAX;step++) {
    anim_a = StandInCharacterAnim(model, a, step);
    anim_b = StandInCharacterAnim(model, b, step);
    if (!anim_a || !anim_b) { return anim_a == anim_b; }
    if (SDL_strcmp(anim_a, anim_b) != 0) { return 0; }
  }
  return 1;
}

/*
 * the move a move is timed as (StandInMoveFrame): the idle, for one playing just the idle's
 * animations, so it carries on at the idle's pace (cortex's one animation sped up as he walked,
 * following crash's run); else itself, following crash
 */
int StandInTimedMove(const char *model, int move) {
  if (SameRun(model, move, STANDIN_MOVE_IDLE)) { return STANDIN_MOVE_IDLE; }
  return move;
}

static int NameListed(char names[][STANDIN_NAME_LENGTH+1], int count, const char *name) {
  int i;

  for (i=0;i<count;i++) {
    if (SDL_strcmp(names[i], name) == 0) { return 1; }
  }
  return 0;
}

/* every animation the character's moves name, each once, in the order the moves name them; how many */
int StandInCharacterAnims(const char *model, char names[][STANDIN_NAME_LENGTH+1]) {
  char name[STANDIN_NAME_LENGTH+1];
  const char *anim;
  int move, step, count;

  count = 0;
  for (move=0;move<STANDIN_MOVE_COUNT;move++) {
    for (step=0;(anim = StandInCharacterAnim(model, move, step));step++) {
      StandInAnimName(anim, name);
      if (!NameListed(names, count, name))
        SDL_strlcpy(names[count++], name, STANDIN_NAME_LENGTH+1);
    }
  }
  return count;
}

static int Corner(const tgeo_polygon *poly, int corner) {
  uint16_t offsets[3];

  offsets[0] = poly->a_idx; offsets[1] = poly->b_idx; offsets[2] = poly->c_idx;
  return offsets[corner] / sizeof(svtx_vertex);
}

/* a triangle by its vertices, whichever corner it starts from */
static uint64_t TriangleKey(int a, int b, int c) {
  int t;

  if (a > b) { t = a; a = b; b = t; }
  if (b > c) { t = b; b = c; c = t; }
  if (a > b) { t = a; a = b; b = t; }
  return ((uint64_t)a << 42) | ((uint64_t)b << 21) | (uint64_t)c;
}

static int CompareKeys(const void *a, const void *b) {
  uint64_t x = *(const uint64_t*)a, y = *(const uint64_t*)b;

  return (x > y) - (x < y);
}

/* a mesh's triangles, sorted to be looked up quickly: a model has hundreds */
typedef struct {
  uint64_t *keys;
  int count;
} sorted_triangles;

static int SortTriangles(standin_mesh mesh, sorted_triangles *sorted) {
  int i;

  sorted->count = mesh.count;
  if (!(sorted->keys = malloc(SDL_max(mesh.count, 1) * sizeof(uint64_t)))) { return 0; }
  for (i=0;i<mesh.count;i++)
    sorted->keys[i] = TriangleKey(Corner(&mesh.polys[i], 0), Corner(&mesh.polys[i], 1), Corner(&mesh.polys[i], 2));
  qsort(sorted->keys, mesh.count, sizeof(uint64_t), CompareKeys);
  return 1;
}

/* the mesh has poly's triangle, its vertices numbered shift lower */
static int HasTriangle(const sorted_triangles *mesh, const tgeo_polygon *poly, int shift) {
  uint64_t key;
  int k;

  for (k=0;k<3;k++) {
    if (Corner(poly, k) - shift < 0) { return 0; }
  }
  key = TriangleKey(Corner(poly, 0) - shift, Corner(poly, 1) - shift, Corner(poly, 2) - shift);
  return bsearch(&key, mesh->keys, mesh->count, sizeof(uint64_t), CompareKeys) != 0;
}

static int SharedTriangles(standin_mesh to, const sorted_triangles *from, int shift) {
  int i, shared;

  shared = 0;
  for (i=0;i<to.count;i++)
    shared += HasTriangle(from, &to.polys[i], shift);
  return shared;
}

int StandInMeshShift(standin_mesh to, standin_mesh from, int *shift) {
  sorted_triangles sorted;
  int k, shared, most;

  if (!to.count || !SortTriangles(from, &sorted)) { return 0; }
  most = 0;
  for (k=-STANDIN_SHIFT_MAX;k<=STANDIN_SHIFT_MAX;k++) {
    shared = SharedTriangles(to, &sorted, k);
    if (shared <= most) { continue; }
    most = shared;
    *shift = k;
  }
  free(sorted.keys);
  return most * 10 >= to.count * 9;
}

static void Absolute(const svtx_frame *frame, int idx, int32_t at[3]) {
  at[0] = frame->x - 128 + frame->vertices[idx].x;
  at[1] = frame->y - 128 + frame->vertices[idx].y;
  at[2] = frame->z - 128 + frame->vertices[idx].z;
}

static uint8_t Relative(int32_t at, int32_t origin) {
  return SDL_clamp(at - (origin - 128), 0, 255);
}

static void PlaceAt(svtx_frame *frame, int idx, const int32_t at[3], const svtx_vertex *normal) {
  frame->vertices[idx] = *normal;
  frame->vertices[idx].x = Relative(at[0], frame->x);
  frame->vertices[idx].y = Relative(at[1], frame->y);
  frame->vertices[idx].z = Relative(at[2], frame->z);
}

static int Partner(standin_mesh to, const sorted_triangles *from, int shift, const svtx_frame *frame,
  svtx_frame *retargeted, uint8_t *placed) {
  int i, k, v;

  for (i=0;i<to.count;i++) {
    if (!HasTriangle(from, &to.polys[i], shift)) { continue; }
    for (k=0;k<3;k++) {
      v = Corner(&to.polys[i], k);
      if (v >= (int)retargeted->length || v - shift >= (int)frame->length) { return 0; }
      retargeted->vertices[v] = frame->vertices[v - shift];
      placed[v] = 1;
    }
  }
  return 1;
}

static int64_t DistanceSquared(const svtx_frame *frame, int a, int b) {
  int32_t at_a[3], at_b[3];
  int64_t sum;
  int axis;

  Absolute(frame, a, at_a);
  Absolute(frame, b, at_b);
  sum = 0;
  for (axis=0;axis<3;axis++)
    sum += (int64_t)(at_a[axis] - at_b[axis]) * (at_a[axis] - at_b[axis]);
  return SDL_max(sum, 1);
}

/* the partnered vertices nearest v in the pose, nearest first */
static int Nearest(const svtx_frame *pose, const uint8_t *partnered, int v, int nearest[STANDIN_RETARGET_NEAREST]) {
  int u, k, count;

  count = 0;
  for (u=0;u<(int)pose->length;u++) {
    if (!partnered[u]) { continue; }
    for (k=count;k>0 && DistanceSquared(pose, v, nearest[k-1]) > DistanceSquared(pose, v, u);k--) {
      if (k < STANDIN_RETARGET_NEAREST) { nearest[k] = nearest[k-1]; }
    }
    if (k < STANDIN_RETARGET_NEAREST) { nearest[k] = u; }
    count = SDL_min(count + 1, STANDIN_RETARGET_NEAREST);
  }
  return count;
}

/* v moved as its nearest partnered vertices are, nearer ones counting more (by 1 over their distance squared) */
static void PlaceByNearest(const svtx_frame *pose, svtx_frame *retargeted, int v, const uint8_t *partnered) {
  int nearest[STANDIN_RETARGET_NEAREST];
  int32_t at[3], posed[3];
  double moved[3] = { 0 }, weight, weights;
  int k, axis, count;

  count = Nearest(pose, partnered, v, nearest);
  weights = 0;
  for (k=0;k<count;k++) {
    weight = 1.0 / DistanceSquared(pose, v, nearest[k]);
    Absolute(retargeted, nearest[k], at);
    Absolute(pose, nearest[k], posed);
    for (axis=0;axis<3;axis++)
      moved[axis] += weight * (at[axis] - posed[axis]);
    weights += weight;
  }
  Absolute(pose, v, at);
  for (axis=0;axis<3;axis++)
    at[axis] += count ? (int32_t)SDL_floor(moved[axis] / weights + 0.5) : 0;
  PlaceAt(retargeted, v, at, &pose->vertices[v]);
}

/*
 * frame, of the from model, as a frame of the to model, whose vertices are numbered shift higher: each vertex where
 * its partner is; one without (a patch of the to model's own) moved as its nearest partnered vertices in pose, a
 * frame of the to model's. not as its neighbours in the mesh: papu papu's back patch is joined to his crotch, and
 * stretched over his hip as his legs swung. 0 if the meshes don't fit their frames
 */
int StandInRetargetFrame(standin_mesh to, standin_mesh from, int shift, const svtx_frame *pose,
  const svtx_frame *frame, svtx_frame *retargeted) {
  static uint8_t placed[STANDIN_RETARGET_VERTICES_MAX];
  sorted_triangles sorted;
  int partnered, v;

  if (pose->length > STANDIN_RETARGET_VERTICES_MAX || !SortTriangles(from, &sorted)) { return 0; }
  memcpy(retargeted, frame, sizeof(svtx_frame));
  retargeted->length = pose->length;
  memset(placed, 0, pose->length);
  partnered = Partner(to, &sorted, shift, frame, retargeted, placed);
  free(sorted.keys);
  if (!partnered) { return 0; }
  for (v=0;v<(int)pose->length;v++) {
    if (!placed[v]) { PlaceByNearest(pose, retargeted, v, placed); }
  }
  return 1;
}

#define WALK_FLOOR 8 /* a piece is on the floor if its lowest point is this near the model's */
#define WALK_KNEE  4 /* a leg's knee: its vertices this near its top; its toe, this near its bottom */
#define WALK_PI    3.14159265358979323846

typedef struct {
  int piece;           /* the root vertex of its piece, from the knee down */
  double knee[3];
  double toe[3];
  double hip[3];
  double stance;       /* the angle (about x) that brings its toe under the hips' middle */
  double splay;        /* the angle (about z) that brings its toe under its own side, a hip's width from the other */
} walk_leg;

typedef struct {
  walk_leg legs[2];
  int thighs;          /* the piece above the knees (the hips, and thighs down to the knee), or -1 */
  double blend;        /* how far above the hips the thighs blend into the body */
} walk_body;

static int PieceRoot(int *parent, int v) {
  while (parent[v] != v) {
    parent[v] = parent[parent[v]];
    v = parent[v];
  }
  return v;
}

/* each vertex's piece (the vertices joined to it by polygons), as a root vertex; -1 for one in no polygon */
static int Pieces(standin_mesh mesh, uint32_t count, int *piece) {
  int i, k, v;

  for (v=0;v<(int)count;v++)
    piece[v] = -1;
  for (i=0;i<mesh.count;i++) {
    for (k=0;k<3;k++) {
      v = Corner(&mesh.polys[i], k);
      if (v >= (int)count) { return 0; }
      if (piece[v] < 0) { piece[v] = v; }
    }
    piece[PieceRoot(piece, Corner(&mesh.polys[i], 0))] = PieceRoot(piece, Corner(&mesh.polys[i], 1));
    piece[PieceRoot(piece, Corner(&mesh.polys[i], 1))] = PieceRoot(piece, Corner(&mesh.polys[i], 2));
  }
  for (v=0;v<(int)count;v++) {
    if (piece[v] >= 0) { piece[v] = PieceRoot(piece, v); }
  }
  return 1;
}

static int32_t LowestOf(const svtx_frame *frame, const int *piece, int of) {
  int32_t at[3], lowest;
  int v;

  lowest = INT32_MAX;
  for (v=0;v<(int)frame->length;v++) {
    if (piece[v] < 0 || (of >= 0 && piece[v] != of)) { continue; }
    Absolute(frame, v, at);
    lowest = SDL_min(lowest, at[1]);
  }
  return lowest;
}

static int32_t HighestOf(const svtx_frame *frame, const int *piece, int of) {
  int32_t at[3], highest;
  int v;

  highest = INT32_MIN;
  for (v=0;v<(int)frame->length;v++) {
    if (piece[v] != of) { continue; }
    Absolute(frame, v, at);
    highest = SDL_max(highest, at[1]);
  }
  return highest;
}

/* the middle of a piece's vertices from height low to high */
static void MiddleOf(const svtx_frame *pose, const int *piece, int of, int32_t low, int32_t high, double middle[3]) {
  int32_t at[3];
  int v, axis, count;

  count = 0;
  middle[0] = middle[1] = middle[2] = 0;
  for (v=0;v<(int)pose->length;v++) {
    if (piece[v] != of) { continue; }
    Absolute(pose, v, at);
    if (at[1] < low || at[1] > high) { continue; }
    for (axis=0;axis<3;axis++)
      middle[axis] += at[axis];
    count++;
  }
  for (axis=0;axis<3;axis++)
    middle[axis] /= count;
}

/* the model's two legs, from the knee down: the pieces on the floor. 0 if it hasn't exactly two */
static int Legs(const svtx_frame *pose, const int *piece, walk_leg legs[2]) {
  int32_t floor, top, bottom;
  int v, k, count;

  floor = LowestOf(pose, piece, -1);
  count = 0;
  for (v=0;v<(int)pose->length;v++) {
    if (piece[v] != v || LowestOf(pose, piece, v) > floor + WALK_FLOOR) { continue; }
    if (count == 2) { return 0; }
    legs[count++].piece = v;
  }
  if (count < 2) { return 0; }
  for (k=0;k<2;k++) {
    top = HighestOf(pose, piece, legs[k].piece);
    bottom = LowestOf(pose, piece, legs[k].piece);
    MiddleOf(pose, piece, legs[k].piece, top - WALK_KNEE, top, legs[k].knee);
    MiddleOf(pose, piece, legs[k].piece, bottom, bottom + WALK_KNEE, legs[k].toe);
  }
  return 1;
}

/* the piece nearest the first knee that isn't a leg: the hips, with the thighs down to the knees */
static int Thighs(const svtx_frame *pose, const int *piece, const walk_leg legs[2]) {
  int32_t at[3];
  double d, nearest;
  int v, axis, thighs;

  thighs = -1;
  nearest = 0;
  for (v=0;v<(int)pose->length;v++) {
    if (piece[v] < 0 || piece[v] == legs[0].piece || piece[v] == legs[1].piece) { continue; }
    Absolute(pose, v, at);
    d = 0;
    for (axis=0;axis<3;axis++)
      d += (at[axis] - legs[0].knee[axis]) * (at[axis] - legs[0].knee[axis]);
    if (thighs < 0 || d < nearest) { nearest = d; thighs = piece[v]; }
  }
  return thighs;
}

static int NearestKnee(const walk_body *body, const int32_t at[3]) {
  double d[2];
  int k, axis;

  for (k=0;k<2;k++) {
    d[k] = 0;
    for (axis=0;axis<3;axis++)
      d[k] += (at[axis] - body->legs[k].knee[axis]) * (at[axis] - body->legs[k].knee[axis]);
  }
  return d[1] < d[0];
}

/*
 * which leg each thigh vertex swings with: below the hips, the thighs are apart, so each part joined below the hips
 * goes with the knee nearest its lowest vertex (not each vertex with its nearest knee: tawna's legs cross); above,
 * where they blend into the body, the nearer hip across. -1 for a vertex not in a thigh
 */
static void ThighSides(standin_mesh mesh, const svtx_frame *pose, const int *piece, const walk_body *body, int *side) {
  static int parent[STANDIN_RETARGET_VERTICES_MAX], lowest[STANDIN_RETARGET_VERTICES_MAX];
  int32_t at[3], low[3];
  int i, k, v, below;

  for (v=0;v<(int)pose->length;v++) {
    side[v] = -1;
    parent[v] = v;
    lowest[v] = v;
  }
  for (i=0;i<mesh.count;i++) {
    for (below=1, k=0;k<3;k++) {
      Absolute(pose, Corner(&mesh.polys[i], k), at);
      below = below && piece[Corner(&mesh.polys[i], k)] == body->thighs && at[1] < body->legs[0].hip[1];
    }
    if (!below) { continue; }
    parent[PieceRoot(parent, Corner(&mesh.polys[i], 0))] = PieceRoot(parent, Corner(&mesh.polys[i], 1));
    parent[PieceRoot(parent, Corner(&mesh.polys[i], 1))] = PieceRoot(parent, Corner(&mesh.polys[i], 2));
  }
  for (v=0;v<(int)pose->length;v++) {
    if (body->thighs < 0 || piece[v] != body->thighs) { continue; }
    Absolute(pose, v, at);
    Absolute(pose, lowest[PieceRoot(parent, v)], low);
    if (at[1] < low[1]) { lowest[PieceRoot(parent, v)] = v; }
  }
  for (v=0;v<(int)pose->length;v++) {
    if (body->thighs < 0 || piece[v] != body->thighs) { continue; }
    Absolute(pose, v, at);
    if (at[1] < body->legs[0].hip[1]) {
      Absolute(pose, lowest[PieceRoot(parent, v)], low);
      side[v] = NearestKnee(body, low);
    } else {
      side[v] = SDL_fabs(at[0] - body->legs[1].hip[0]) < SDL_fabs(at[0] - body->legs[0].hip[0]);
    }
  }
}

static int NearestOfPiece(const svtx_frame *pose, const int *piece, int of, const double to[3]) {
  int32_t at[3];
  double d, nearest;
  int v, axis, found;

  found = -1;
  nearest = 0;
  for (v=0;v<(int)pose->length;v++) {
    if (piece[v] != of) { continue; }
    Absolute(pose, v, at);
    d = 0;
    for (axis=0;axis<3;axis++)
      d += (at[axis] - to[axis]) * (at[axis] - to[axis]);
    if (found < 0 || d < nearest) { nearest = d; found = v; }
  }
  return found;
}

/* whether a and b are joined by polygons of their piece lying no higher than height */
static int JoinedBelow(standin_mesh mesh, const svtx_frame *pose, const int *piece, int a, int b, int32_t height) {
  static int parent[STANDIN_RETARGET_VERTICES_MAX];
  int32_t at[3];
  int i, k, v, below;

  for (v=0;v<(int)pose->length;v++)
    parent[v] = v;
  for (i=0;i<mesh.count;i++) {
    for (below=1, k=0;k<3;k++) {
      Absolute(pose, Corner(&mesh.polys[i], k), at);
      below = below && piece[Corner(&mesh.polys[i], k)] == piece[a] && at[1] <= height;
    }
    if (!below) { continue; }
    parent[PieceRoot(parent, Corner(&mesh.polys[i], 0))] = PieceRoot(parent, Corner(&mesh.polys[i], 1));
    parent[PieceRoot(parent, Corner(&mesh.polys[i], 1))] = PieceRoot(parent, Corner(&mesh.polys[i], 2));
  }
  return PieceRoot(parent, a) == PieceRoot(parent, b);
}

/*
 * the height where the thighs join, from below: crash, carrying tawna in the ending, has feet of their own and both
 * legs in one piece, so a shin's length above his feet is at his shins. 0 if they don't join
 */
static int32_t ThighsJoin(standin_mesh mesh, const svtx_frame *pose, const int *piece, const walk_body *body) {
  int32_t low, high, mid;
  int a, b;

  if (body->thighs < 0) { return 0; }
  a = NearestOfPiece(pose, piece, body->thighs, body->legs[0].knee);
  b = NearestOfPiece(pose, piece, body->thighs, body->legs[1].knee);
  low = LowestOf(pose, piece, body->thighs);
  high = HighestOf(pose, piece, body->thighs);
  if (a == b || !JoinedBelow(mesh, pose, piece, a, b, high)) { return 0; }
  while (low < high) {
    mid = low + (high - low) / 2;
    if (JoinedBelow(mesh, pose, piece, a, b, mid)) { high = mid; } else { low = mid + 1; }
  }
  return high;
}

/* each hip: the middle of the top of its thigh, at the hips' height; over its knee, for a leg without a thigh */
static void Hips(const svtx_frame *pose, const int *piece, const int *side, walk_body *body, double hip_y) {
  double sum[2][2];
  int32_t at[3];
  int count[2], v, k;

  memset(sum, 0, sizeof(sum));
  count[0] = count[1] = 0;
  for (v=0;v<(int)pose->length;v++) {
    if (side[v] < 0) { continue; }
    Absolute(pose, v, at);
    if (at[1] >= hip_y || at[1] < hip_y - body->blend) { continue; }
    sum[side[v]][0] += at[0];
    sum[side[v]][1] += at[2];
    count[side[v]]++;
  }
  for (k=0;k<2;k++) {
    body->legs[k].hip[0] = count[k] ? sum[k][0] / count[k] : body->legs[k].knee[0];
    body->legs[k].hip[1] = hip_y;
    body->legs[k].hip[2] = count[k] ? sum[k][1] / count[k] : body->legs[k].knee[2];
  }
}

/*
 * each leg tipped across (about z, at its hip) to put its toe under its own side: the hips' middle, a hip's width
 * apart (at least half a thigh's length: tawna's hips are at one place across, one ahead of the other), the leg whose
 * toe is further along x on that side
 */
static void Splay(walk_body *body) {
  double middle, half, target, dx, dy, r;
  int k, plus;

  middle = (body->legs[0].hip[0] + body->legs[1].hip[0]) / 2;
  half = SDL_max(SDL_fabs(body->legs[0].hip[0] - body->legs[1].hip[0]),
    (body->legs[0].hip[1] - (body->legs[0].knee[1] + body->legs[1].knee[1]) / 2) / 2) / 2;
  plus = body->legs[1].toe[0] > body->legs[0].toe[0];
  for (k=0;k<2;k++) {
    target = (k == plus ? half : -half) + middle - body->legs[k].hip[0];
    dx = body->legs[k].toe[0] - body->legs[k].hip[0];
    dy = body->legs[k].hip[1] - body->legs[k].toe[1];
    r = SDL_sqrt(dx*dx + dy*dy);
    body->legs[k].splay = SDL_asin(SDL_clamp(target / r, -1, 1)) - SDL_atan2(dx, dy);
  }
}

/*
 * how its legs swing, facing the way crash does (along z): each from a hip a shin's length above its knees (the same
 * height for both, as tawna stands with one knee bent), first brought under its own side, and under the hips' middle
 * front to back (tawna's thighs are one ahead of the other: under its own hip, one foot stayed ahead, and half her
 * stride crossed). 0 for a model without two legs of their own
 */
static int Body(standin_mesh mesh, const svtx_frame *pose, int *piece, int *side, walk_body *body) {
  double hip_y, middle, dz, dy, r;
  int k;

  if (!Pieces(mesh, pose->length, piece) || !Legs(pose, piece, body->legs)) { return 0; }
  hip_y = 0;
  for (k=0;k<2;k++)
    hip_y += (2*body->legs[k].knee[1] - body->legs[k].toe[1]) / 2;
  body->thighs = Thighs(pose, piece, body->legs);
  hip_y = SDL_max(hip_y, ThighsJoin(mesh, pose, piece, body));
  body->blend = SDL_max((hip_y - (body->legs[0].knee[1] + body->legs[1].knee[1]) / 2) / 3, 1);
  for (k=0;k<2;k++) {
    body->legs[k].hip[0] = body->legs[k].knee[0];
    body->legs[k].hip[1] = hip_y;
    body->legs[k].hip[2] = body->legs[k].knee[2];
  }
  ThighSides(mesh, pose, piece, body, side);
  Hips(pose, piece, side, body, hip_y);
  Splay(body);
  middle = (body->legs[0].hip[2] + body->legs[1].hip[2]) / 2;
  for (k=0;k<2;k++) {
    dz = body->legs[k].toe[2] - body->legs[k].hip[2];
    dy = hip_y - body->legs[k].toe[1];
    r = SDL_sqrt(dz*dz + dy*dy);
    body->legs[k].stance = SDL_asin(SDL_clamp((middle - body->legs[k].hip[2]) / r, -1, 1)) - SDL_atan2(dz, dy);
  }
  return 1;
}

/* p turned by angle about the line through centre along axis (unit length) */
static void Turned(const double p[3], const double centre[3], const double axis[3], double angle, double out[3]) {
  double d[3], cross[3], dot, c, s;
  int i;

  for (i=0;i<3;i++)
    d[i] = p[i] - centre[i];
  cross[0] = axis[1]*d[2] - axis[2]*d[1];
  cross[1] = axis[2]*d[0] - axis[0]*d[2];
  cross[2] = axis[0]*d[1] - axis[1]*d[0];
  dot = axis[0]*d[0] + axis[1]*d[1] + axis[2]*d[2];
  c = SDL_cos(angle);
  s = SDL_sin(angle);
  for (i=0;i<3;i++)
    out[i] = centre[i] + d[i]*c + cross[i]*s + axis[i]*dot*(1 - c);
}

static int8_t NormalPart(double part) {
  return (int8_t)SDL_clamp((int)SDL_floor(part + 0.5), -127, 127);
}

/* v of pose, bent by bend about the knee (0 for a thigh), splayed by splay and swung by swing about the hip */
static void Swing(const svtx_frame *pose, int v, const walk_leg *leg, const double across[3], double bend,
  double splay, double swing, svtx_frame *walked) {
  static const double origin[3] = { 0, 0, 0 }, forward[3] = { 0, 0, 1 };
  const svtx_vertex *from;
  double p[3], bent[3], splayed[3], out[3];
  int32_t at[3];
  int i;

  Absolute(pose, v, at);
  for (i=0;i<3;i++)
    p[i] = at[i];
  Turned(p, leg->knee, across, bend, bent);
  Turned(bent, leg->hip, forward, splay, splayed);
  Turned(splayed, leg->hip, across, swing, out);
  for (i=0;i<3;i++)
    at[i] = (int32_t)SDL_floor(out[i] + 0.5);
  from = &pose->vertices[v];
  PlaceAt(walked, v, at, from);
  p[0] = from->normal_x; p[1] = from->normal_y; p[2] = from->normal_z;
  Turned(p, origin, across, bend, bent);
  Turned(bent, origin, forward, splay, splayed);
  Turned(splayed, origin, across, swing, out);
  walked->vertices[v].normal_x = NormalPart(out[0]);
  walked->vertices[v].normal_y = NormalPart(out[1]);
  walked->vertices[v].normal_z = NormalPart(out[2]);
}

/* the thighs, each with its leg: whole below the hips (tawna's shorts' legs with them), and less above, into the body */
static void SwingThighs(const svtx_frame *pose, const int *side, const walk_body *body, const double swing[2],
  svtx_frame *walked) {
  static const double across[3] = { -1, 0, 0 };
  double hip_y, weight;
  int32_t at[3];
  int v;

  hip_y = body->legs[0].hip[1];
  for (v=0;v<(int)pose->length;v++) {
    if (side[v] < 0) { continue; }
    Absolute(pose, v, at);
    if (at[1] >= hip_y + body->blend) { continue; }
    weight = SDL_min((hip_y + body->blend - at[1]) / body->blend, 1);
    Swing(pose, v, &body->legs[side[v]], across, 0, weight * body->legs[side[v]].splay, weight * swing[side[v]], walked);
  }
}

/*
 * a step of a walk built from pose, of a model facing the way crash does: each leg (a piece on the floor, from the
 * knee down, and the thigh above it in the hips' piece), brought under its hip, swings from it, forward and back
 * opposite the other; a leg coming forward bends at the knee. the frame kept on the floor by its lowest point, so it
 * bobs as the legs spread. 0 for a model without two legs of their own
 */
int StandInWalkFrame(standin_mesh mesh, const svtx_frame *pose, int step, svtx_frame *walked) {
  static const double across[3] = { -1, 0, 0 };
  static int piece[STANDIN_RETARGET_VERTICES_MAX], side[STANDIN_RETARGET_VERTICES_MAX];
  walk_body body;
  double phase, swing[2], bend[2];
  int v, k;

  if (pose->length > STANDIN_RETARGET_VERTICES_MAX || !Body(mesh, pose, piece, side, &body)) { return 0; }
  memcpy(walked, pose, sizeof(svtx_frame) + pose->length*sizeof(svtx_vertex));
  for (k=0;k<2;k++) {
    phase = 2 * WALK_PI * step / STANDIN_WALK_STEPS + k * WALK_PI;
    swing[k] = body.legs[k].stance + STANDIN_WALK_SWING * WALK_PI / 180 * SDL_sin(phase);
    bend[k] = -STANDIN_WALK_BEND * WALK_PI / 180 * SDL_max(SDL_cos(phase), 0);
  }
  for (v=0;v<(int)pose->length;v++) {
    for (k=0;k<2;k++) {
      if (piece[v] == body.legs[k].piece) {
        Swing(pose, v, &body.legs[k], across, bend[k], body.legs[k].splay, swing[k], walked);
      }
    }
  }
  SwingThighs(pose, side, &body, swing, walked);
  walked->y += LowestOf(pose, piece, -1) - LowestOf(walked, piece, -1);
  return 1;
}

/* walks built at load, by the made-up names the move table gives them, and the poses they're built from */
static const char *built_walks[][2] = {
  { "TaWkV", "Ta1BV:12-12" }, /* tawna: her two animations pose, neither walks */
  { "TcWkV", "Ta1VV:0-0" }, /* crash, carrying tawna: his animations bounce her about */
};

/* the pose a built walk is built from; 0 for an animation from the game's files */
const char *StandInBuiltWalkPose(const char *anim) {
  size_t i;

  for (i=0;i<sizeof(built_walks)/sizeof(built_walks[0]);i++) {
    if (!strcmp(built_walks[i][0], anim)) { return built_walks[i][1]; }
  }
  return 0;
}
