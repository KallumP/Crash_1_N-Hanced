#include <stdlib.h>
#include <string.h>
#include <SDL2/SDL.h>
#include "standin.h"
#include "borrow.h"
#include "standin_frame.h"

static int IsTextured(tgeo_texinfo *info) {
  return info->type == 1;
}

static uint32_t InfoWords(uint32_t *at) {
  size_t size;

  size = IsTextured(reinterpret_cast<tgeo_texinfo*>(at)) ? sizeof(tgeo_texinfo) : sizeof(tgeo_colinfo);
  return size / sizeof(uint32_t);
}

/* texinfo_count is how many words they take, not how many there are */
#define EACH_INFO(header, at, word) \
  for (word=0, at=reinterpret_cast<uint32_t*>((header)->texinfos); word<(header)->texinfo_count; \
    word+=InfoWords(at), at+=InfoWords(at))

/* textures still name their page (odd, as names are) until they're linked */
static int NamesItsPage(tgeo_texinfo *info) {
  return IsTextured(info) && (info->tpage & 1);
}

static int HasEveryPage(tgeo_header *header, standin_probe probe) {
  tgeo_texinfo *info;
  uint32_t *at, word;

  EACH_INFO(header, at, word) {
    info = reinterpret_cast<tgeo_texinfo*>(at);
    if (NamesItsPage(info) && !probe(info->tpage)) { return 0; }
  }
  return 1;
}

/* as TgeoOnLoad does for the level's own models; 0, linking none, if the level hasn't every page */
int StandInLinkTextures(tgeo_header *header, standin_probe probe) {
  tgeo_texinfo *info;
  uint32_t *at, word;

  if (!HasEveryPage(header, probe)) { return 0; }
  EACH_INFO(header, at, word) {
    info = reinterpret_cast<tgeo_texinfo*>(at);
    if (NamesItsPage(info))
      info->tpage = (uint32_t)probe(info->tpage);
  }
  return 1;
}

/* the game culls polygons facing away unless told not to, and a model it only shows from one side may have none on
   the other */
void StandInDrawBothSides(tgeo_header *header) {
  uint32_t *at, word;

  EACH_INFO(header, at, word)
    reinterpret_cast<tgeo_colinfo*>(at)->no_cull = 1;
}

#define AXES 3
#define MODEL_ITEMS 2 /* its header, then its polygons */

typedef struct {
  int axis;
  uint8_t open;     /* the side with no polygons */
  uint8_t covered;  /* and the side opposite, with some */
  int turned_axis;  /* the one a half turn of the side swaps the edges of */
  int turned_sum;   /* those edges added: a place on the side taken from this is its place turned */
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

static uint32_t PolysOnSide(const tgeo_polygon *polys, uint32_t count, const svtx_frame *frame, int axis,
  uint8_t side) {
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

static void HalfTurn(const svtx_frame *frame, box_side *side) {
  uint8_t lo, hi;

  side->turned_axis = side->axis == 0 ? 2 : 0;
  Extent(frame, side->turned_axis, &lo, &hi);
  side->turned_sum = lo + hi;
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

/* where a vertex on the covered side goes on the open one: across the box and to the other edge, the side turned half
   round, so that what's written on it reads the right way */
static uint8_t AcrossCoord(const svtx_vertex *v, int axis, const box_side *side) {
  if (axis == side->axis) { return side->open; }
  if (axis == side->turned_axis) { return side->turned_sum - Coord(v, axis); }
  return Coord(v, axis);
}

static int IsAcross(const svtx_vertex *from, const svtx_vertex *to, const box_side *side) {
  int axis;

  for (axis=0;axis<AXES;axis++) {
    if (Coord(to, axis) != AcrossCoord(from, axis, side)) { return 0; }
  }
  return 1;
}

static int VertexAcross(const svtx_frame *frame, uint16_t offset, const box_side *side, uint16_t *across) {
  const svtx_vertex *v;
  uint32_t i;

  v = VertexAt(frame, offset);
  for (i=0;i<frame->length;i++) {
    if (IsAcross(v, &frame->vertices[i], side)) {
      *across = i * sizeof(svtx_vertex);
      return 1;
    }
  }
  return 0;
}

static int PolyAcross(const tgeo_polygon *poly, const svtx_frame *frame, const box_side *side,
  tgeo_polygon *across) {
  *across = *poly;
  return VertexAcross(frame, poly->a_idx, side, &across->a_idx)
    && VertexAcross(frame, poly->b_idx, side, &across->b_idx)
    && VertexAcross(frame, poly->c_idx, side, &across->c_idx);
}

/* a side whose two edges don't match has no vertices to turn onto */
static int SideTurns(const tgeo_polygon *polys, uint32_t count, const svtx_frame *frame, const box_side *side) {
  tgeo_polygon across;
  uint32_t i;

  for (i=0;i<count;i++) {
    if (PolyOnSide(&polys[i], frame, side->axis, side->covered) && !PolyAcross(&polys[i], frame, side, &across))
      return 0;
  }
  return 1;
}

static size_t EntrySize(const entry *en) {
  return en->item_offsets[en->item_count];
}

/*
 * a model the camera only ever sees from some sides can have none on the others (a box has no
 * back), so the side opposite one it has is given that one's polygons, turned half round onto it.
 * returns a new model, its items still offsets, or 0 if it has no open side they fit
 */
entry *StandInClosedModel(entry *model, const svtx_frame *frame) {
  tgeo_header *header;
  tgeo_polygon *polys, *added;
  box_side side;
  entry *closed;
  uint32_t i, count, extra, copied;

  if (model->item_count != MODEL_ITEMS) { return 0; }
  header = reinterpret_cast<tgeo_header*>(reinterpret_cast<uint8_t*>(model) + model->item_offsets[0]);
  polys = reinterpret_cast<tgeo_polygon*>(reinterpret_cast<uint8_t*>(model) + model->item_offsets[1]);
  count = header->poly_count;
  if (!OpenSide(polys, count, frame, &side)) { return 0; }
  HalfTurn(frame, &side);
  if (!SideTurns(polys, count, frame, &side)) { return 0; }
  copied = PolysOnSide(polys, count, frame, side.axis, side.covered);
  closed = static_cast<entry*>(malloc(EntrySize(model) + copied*sizeof(tgeo_polygon)));
  if (!closed) { return 0; }
  memcpy(closed, model, EntrySize(model));
  added = reinterpret_cast<tgeo_polygon*>(reinterpret_cast<uint8_t*>(closed) + model->item_offsets[2]);
  for (i=0, extra=0;i<count;i++) {
    if (PolyOnSide(&polys[i], frame, side.axis, side.covered))
      PolyAcross(&polys[i], frame, &side, &added[extra++]);
  }
  reinterpret_cast<tgeo_header*>(reinterpret_cast<uint8_t*>(closed) + closed->item_offsets[0])->poly_count += extra;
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
    info = reinterpret_cast<tgeo_texinfo*>(at);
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
    anim = reinterpret_cast<gool_anim*>(&anims[at]);
    length = AnimSize(anim, size - at);
    if (length == NO_SIZE || at + length > size) { return 0; }
    if (i == idx) { return anim->type == GOOL_ANIM_TYPE_SPRITE && anim->length > 0 ? &anim->s : 0; }
  }
  return 0;
}

#define CODE_ANIMS_ITEM 5 /* an object's code entry's animations, its sprites among them */

/* a code entry's sprite (StandInSpriteAnim), its items pointers */
gool_sprite_anim *StandInCodeSprite(entry *code, int idx) {
  if (code->item_count <= CODE_ANIMS_ITEM) { return 0; }
  return StandInSpriteAnim(code->items[CODE_ANIMS_ITEM],
    code->item_offsets[CODE_ANIMS_ITEM+1] - code->item_offsets[CODE_ANIMS_ITEM], idx);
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

/* lifted to the standing pose's feet */
int32_t StandInAboveFloorY(const svtx_frame *frame, const svtx_frame *standing) {
  int32_t feet, lowest;

  feet = standing->y + LowestY(standing);
  lowest = frame->y + LowestY(frame);
  return lowest < feet ? frame->y + feet - lowest : frame->y;
}

#define LOW_LEAP_PART 4

/* a quarter as far above the standing pose's feet: a boss's leap across his arena, for a run */
int32_t StandInLowLeapY(const svtx_frame *frame, const svtx_frame *standing) {
  int32_t rise;

  rise = frame->y + LowestY(frame) - (standing->y + LowestY(standing));
  return rise < 0 ? frame->y - rise : frame->y - rise + rise / LOW_LEAP_PART;
}

#define KEPT_ABOVE_FLOOR 1 /* each frame kept above the floor, not just its standing pose */
#define SPINS            2 /* turns round, tumbles and rolls as it's drawn (StandInSpin) */
#define CENTRED          4 /* drawn to one side of its middle, so moved over crash (StandInCentreShift) */
#define OWN_MODEL        8 /* drawn with its own model, not retargeted onto a chosen one's mesh */
#define LOW_LEAPS        16 /* each frame brought near the floor (StandInLowLeapY) */

typedef const char *move_anims[STANDIN_RUN_MAX]; /* played in turn */

typedef struct {
  move_anims idle;
  move_anims run;
  move_anims jump;
  move_anims fall;
  move_anims spin;
  move_anims death;
} model_moves;

/* everything a model is drawn with, beyond its own model: 0 for anything that's as it is */
typedef struct {
  const char *model;  /* or a sprite's object's code */
  model_moves moves;
  int size;           /* a percentage of its own; 0 for 100 */
  int pace;           /* game frames to each frame of its animations; 0 for 1 */
  uint32_t turn;      /* how far round it's turned to face the way crash does */
  int float_percent;  /* of crash's height above the floor (below 0, sunk) */
  int bob_percent;    /* of crash's height, up and down as it floats */
  int flags;
} model_profile;

#define IDLE(...)  .idle = { __VA_ARGS__ }
#define RUN(...)   .run = { __VA_ARGS__ }
#define JUMP(...)  .jump = { __VA_ARGS__ }
#define FALL(...)  .fall = { __VA_ARGS__ }
#define SPIN(...)  .spin = { __VA_ARGS__ }
#define DEATH(...) .death = { __VA_ARGS__ }
#define EVERY_MOVE(...) { IDLE(__VA_ARGS__), RUN(__VA_ARGS__), JUMP(__VA_ARGS__), FALL(__VA_ARGS__), \
  SPIN(__VA_ARGS__), DEATH(__VA_ARGS__) }

/*
 * a move with no animations holds the chosen animation's first frame. "NAME:a-b" plays frames a to b ("n-n" holds
 * one, a > b plays them backwards); sizes bring big models nearer crash's height
 */
static const model_profile profiles[] = {
  /* characters */
  { "Pin1G", { IDLE("PiG3V"), RUN("PiG2V"), JUMP("PiF2V"), FALL("PiF2V"), SPIN("PiG3V"), DEATH("PiF2V") },
    .size = 70 }, /* pinstripe */
  { "KS1xG", { IDLE("KS1xV", "KS2xV", "KS3xV", "KS4xV", "KS5xV", "KS6xV", "KS7xV", "KS8xV"), RUN("KH1xV"),
    JUMP("KS3xV"), FALL("KS3xV"), SPIN("KS6xV"), DEATH("KS3xV") },
    .size = 55, .float_percent = -10 }, /* koala kong: 3.8 times crash's height; sunk to his shadow */
  { "Che1G", { IDLE("ChA2V", "ChA4V", "ChA3V"), RUN("ChI5V"), SPIN("ChH3V") },
    .size = 70 }, /* papu papu: his staff slams, and his walk and spin from his other models */
  { "RS1nG", { IDLE("RS1nV"), RUN("RS2nV"), SPIN("RS3nV") },
    .size = 70, .flags = KEPT_ABOVE_FLOOR }, /* ripper roo: his idle stretches his feet 70 below where it starts */
  { "BM1rG", { IDLE("BM8rV:0-0"), RUN("BM7rV"), JUMP("BM8rV:0-0"), FALL("BM8rV:0-0"), SPIN("BM8rV:0-0"),
    DEATH("BM8rV:0-0") }, .size = 60 }, /* mutant n. brio: upright but running (BM8rV's start: the others bend him) */
  { "BS1rG", { IDLE("BP1rV", "BP2rV", "BL1rV", "BL2rV", "BL3rV") } }, /* n. brio */
  { "CS1BG", EVERY_MOVE("CS1BV:0-10", "CS1BV:10-0"),
    .size = 85, .turn = STANDIN_QUARTER_TURN }, /* cortex, bonus rounds: no cut of CS1BV loops without a drop */
  { "Ta1BG", { IDLE("Ta1BV:12-12"), RUN("TaWkV") },
    .size = 80, .turn = 3*STANDIN_QUARTER_TURN }, /* tawna, bonus rounds: her most upright pose, and a walk built */
  { "Ta1VG", { IDLE("Ta1VV:0-0"), RUN("TcWkV") },
    .size = 65, .turn = 3*STANDIN_QUARTER_TURN }, /* tawna and crash, the ending: crash at his own height */
  { "Ls1FG", { IDLE("LW3FV:1-1"), RUN("LW1FV"), SPIN("LW2FV") }, .size = 80 }, /* the lab assistant: both feet down */
  { "LW1EG", { IDLE("LW2EV"), RUN("LW2EV"), SPIN("LW1EV") }, .size = 80 }, /* stormy ascent's lab assistant */
  { "Fat1G", EVERY_MOVE("FaS2V:15-15"), .size = 70 }, /* the toxic waste worker: as he lifts a barrel, most upright */
  { "Na1iG", { IDLE("Na1iV:0-0"), RUN("Na1iV"), SPIN("Na2iV") },
    .size = 90, .flags = KEPT_ABOVE_FLOOR }, /* the native with a shield: his walk dips 9 */
  { "GD15G", .size = 40 }, /* the dog, cut from the game */

  /* enemies and creatures */
  { "NS1hG", { IDLE("NS1hV", "NS2hV"), RUN("NS1hV", "NS2hV") },
    .size = 50, .flags = CENTRED }, /* the spit roast hog: it turns on a spit off to its side */
  { "SlimG", { IDLE("SliSV"), RUN("SliSV"), SPIN("SliLV") },
    .size = 80, .flags = KEPT_ABOVE_FLOOR }, /* the gunman: raising his guns sits him 23 lower */
  { "Cr19G", { IDLE("Cr19V"), RUN("Cr19V"), SPIN("Cr29V:0-0") },
    .flags = KEPT_ABOVE_FLOOR }, /* the crab: raising its claws sits it 39 lower */
  { "Tu19G", { IDLE("Tu19V"), RUN("Tu19V"), JUMP("Tu29V:3-3"), FALL("Tu29V:3-3"), SPIN("Tu29V"), DEATH("Tu59V") },
    .flags = KEPT_ABOVE_FLOOR }, /* the turtle: its flip dips 15 lower */
  { "Mo1fG", { IDLE("Mo2fV"), RUN("Mo2fV"), JUMP("Mo1fV"), SPIN("Mo3fV") },
    .flags = KEPT_ABOVE_FLOOR }, /* the monkey: its hop dips 46 lower */
  { "WartG", { IDLE("WarRV:0-0"), RUN("WarRV"), SPIN("WarHV") } }, /* the warthog */
  { "LizgG", { IDLE("LizgV:0-0"), RUN("LizgV:40-52", "LizgV:0-8", "LizgV:8-0", "LizgV:52-40"),
    JUMP("LizgV:10-30") } }, /* the lizard: its run, its leap's frames on the ground, forward and back */
  { "Sp1sG", { IDLE("Sp1sV"), RUN("Sp1sV") } }, /* the spider */
  { "JuPcG", { IDLE("JuPcV"), RUN("JuPcV"), SPIN("JupcV") } }, /* the venus flytrap */
  { "JuB9G", { IDLE("JuB9V"), RUN("JuB9V") },
    .size = 300, .pace = 2, .float_percent = 60 }, /* the butterfly: 0.17 times crash's height; a flap not a blur */
  { "Ba1sG", { IDLE("Ba1sV"), RUN("Ba1sV") }, .float_percent = 40 }, /* the bat */
  { "Ba1wG", { IDLE("Ba1wV"), RUN("Ba1wV") }, .float_percent = 40 }, /* the same bat, in another level */
  { "Ig1wG", { IDLE("Ig1wV"), RUN("Ig1wV") } }, /* the iguana */
  { "PRE1G", { IDLE("PREAV"), RUN("PREAV") }, .float_percent = 50, .bob_percent = 8 }, /* the spiked robot */
  { "PRS1G", { IDLE("PRSSV"), RUN("PRSSV") } }, /* the robot */
  { "Psr5G", { IDLE("Psr5V"), RUN("Psr5V") }, .flags = SPINS }, /* the camera robot */
  { "RV1fG", { IDLE("RV1fV"), RUN("RV1fV"), SPIN("RV2fV", "RV4fV") } }, /* the river plant */

  /* crash 2's, each named for its game as SequelModelName does */
  { "Cr102", { IDLE("Cr10V"), RUN("CrR0V"), JUMP("CJS1V"), FALL("CJU1V"), SPIN("WiBlV"), DEATH("CfS1V:5-5") } }, /* crash */
  { "WiBl2", .flags = OWN_MODEL }, /* his spin, a whirlwind */
  { "SW1E2", { IDLE("SW1EV:0-0"), RUN("SW1EV"), SPIN("SW1EV:10-20") }, .size = 85 }, /* coco */
  { "Co572", { IDLE("Co57V:0-0"), RUN("Co57V:0-0"), SPIN("Co57V") }, .size = 80 }, /* cortex: but upright, he tumbles */
  { "NI1s2", { IDLE("NI1sV"), RUN("NI1sV") }, .size = 90 }, /* n. gin */
  { "BW1E2", { IDLE("BW1EV:0-140", "BW1EV:140-0"), RUN("BW1EV:0-140", "BW1EV:140-0"), SPIN("BW2EV") },
    .size = 85 }, /* n. brio: he leans over after frame 140 */
  { "Tz132", { IDLE("Tz23V", "Tz33V", "Tz43V"), RUN("Tj13V"), JUMP("Tj13V:10-24"), FALL("Tj13V:24-24"),
    SPIN("Tfb3V") }, .size = 70, .flags = LOW_LEAPS }, /* tiny tiger: he has no walk, only leaps */
  { "Ro262", { IDLE("Ro66V"), RUN("Ro86V"), SPIN("Rod6V") }, .size = 55 }, /* ripper roo, on his cane */
  { "Kj182", .size = 75 }, /* komodo joe */
  { "Km382", { IDLE("Km58V:0-0"), RUN("Km58V:0-0"), SPIN("Km58V") }, .size = 85 }, /* komodo moe */
  { "Cb1t2", { IDLE("Cb9tV:42-54", "Cb9tV:54-42"), RUN("Cf1tV"), JUMP("CbetV"), FALL("CbetV:6-6"), SPIN("CbctV", "CbctV:6-0"),
    DEATH("Cb2tV:12-12") }, .size = 130, .pace = 2, .flags = KEPT_ABOVE_FLOOR }, /* polar (sequel_parts.h) */
  { "Cda02", { IDLE("CdA0V:12-40"), RUN("CdA0V:12-40") }, .float_percent = 20 }, /* crash's angel, its wings out */

  { "LJ1l2", { IDLE("LJ1lV:0-0"), RUN("LJ1lV"), SPIN("LJ3lV") }, .size = 75 }, /* the lumberjack */
  { "We1a2", { IDLE("We3aV"), RUN("We1aV"), SPIN("We5aV", "We6aV") }, .size = 60 }, /* the welder */
  { "AB102", { IDLE("AB10V:0-0"), RUN("AB10V"), SPIN("AB10V") }, .size = 75 }, /* the digger */
  { "SL1i2", { IDLE("SL1iV"), RUN("SL1iV"), SPIN("SL2iV:0-19") },
    .size = 55, .float_percent = 15 }, /* the lab assistant in space */
  { "Go2f2", .size = 65 }, /* the gorilla: his one animation throws him off his level */
  { "Mo1f2", { IDLE("Mo1fV"), RUN("Mo2fV"), SPIN("Mo4fV") }, .flags = KEPT_ABOVE_FLOOR }, /* the monkey */
  { "Pa1n2", { IDLE("Pa2nV"), RUN("Pa1nV"), SPIN("Pa3nV") },
    .size = 45, .flags = KEPT_ABOVE_FLOOR }, /* the polar bear */
  { "Pe2e2", { IDLE("Pe4eV"), RUN("Pe2eV"), JUMP("Pe3eV:7-21"), FALL("Pe3eV:7-21"), SPIN("Pe3eV"),
    DEATH("Pe4hV") } }, /* the penguin */
  { "Se1t2", { IDLE("Se1tV"), RUN("Se1tV") } }, /* the seal */
  { "Or1t2", .size = 28 }, /* the orca: 4 times crash's height, and its one animation dives */
  { "Po1e2", { IDLE("Po4eV"), RUN("Po1eV"), SPIN("Po3eV") }, .flags = KEPT_ABOVE_FLOOR }, /* the porcupine */
  { "Ar2l2", { IDLE("Ar3lV:0-0"), RUN("Ar3lV"), SPIN("Ar4lV") }, .size = 130 }, /* the armadillo */
  { "Tu1l2", { IDLE("Tu1lV:0-0"), RUN("Tu1lV"), JUMP("Tu2lV"), FALL("Tu2lV"), SPIN("Tu3lV"), DEATH("Tu3lV:8-8") } },
  { "Ts1l2", { IDLE("Ts1lV:0-0"), RUN("Ts1lV"), SPIN("Ts3lV") }, .size = 130 }, /* the turtles */
  { "Ig1l2", { IDLE("Ig1lV:0-20"), RUN("Ig1lV:0-20"), SPIN("Ig1lV:26-48") } }, /* the lizard */
  { "Lp1c2", { IDLE("Lp1cV"), RUN("Lp3cV") }, .size = 85 }, /* the frilled lizard */
  { "Hp1p2", { IDLE("Hp1pV:0-32"), RUN("Hp1pV:0-32"), SPIN("Hp1pV:64-96") },
    .flags = KEPT_ABOVE_FLOOR }, /* the hippo, as much of it as is out of the water */
  { "Pa1p2", { IDLE("Pa1pV"), RUN("Pa1pV") }, .size = 160, .flags = KEPT_ABOVE_FLOOR }, /* the piranha, flopping */
  { "Cr1F2", { IDLE("Cr1FV"), RUN("Cr1FV") } }, /* the crab */
  { "Pb1c2", { IDLE("Pb1cV:0-0"), RUN("Pb1cV") }, .size = 120 }, /* the mouse */
  { "Ra1a2", { IDLE("Ra1aV"), RUN("Ra3aV"), SPIN("Ra2aV") }, .size = 130 }, /* the horned rat */
  { "Sw1b2", { IDLE("Sw2bV"), RUN("Sw2bV") }, .size = 150 }, /* the rat */
  { "Di1b2", { IDLE("Di1bV"), RUN("Di1bV") }, .size = 60, .float_percent = 40 }, /* the vulture */
  { "Be1l2", { IDLE("Be1lV"), RUN("Be1lV") }, .size = 150, .float_percent = 50 }, /* the bee */
  { "JuBb2", { IDLE("JuBbV"), RUN("JuBbV") }, .size = 300, .pace = 2, .float_percent = 60 }, /* the butterfly */
  { "Ep1n2", { IDLE("Ep1nV"), RUN("Ep1nV"), SPIN("Ep2nV"), DEATH("Ep3nV") }, .size = 50 }, /* the flytrap */
  { "Rw1g2", { IDLE("Rw1gV:0-0"), RUN("Rw1gV") }, .size = 65, .flags = KEPT_ABOVE_FLOOR }, /* the walking robot */
  { "Sc1a2", { IDLE("Sc1aV"), RUN("Sc1aV"), SPIN("Sc2aV") } }, /* the robot bug */

  { "Ba102", EVERY_MOVE("Ba10V") }, { "Bs102", EVERY_MOVE("Bs10V") }, { "BS202", EVERY_MOVE("BS20V") }, /* crates */
  { "WD102", .float_percent = 55, .bob_percent = 8 }, { "WD302", .float_percent = 55, .bob_percent = 8 },
  { "Cry12", .size = 60, .float_percent = 30, .bob_percent = 8 }, /* the crystal */

  /* crash 3's */
  { "Cr103", { IDLE("Cr10V"), RUN("CrR0V"), JUMP("CJS1V"), FALL("CJU1V"), SPIN("WiBlV"), DEATH("CfS1V:5-5") } }, /* crash */
  { "WiBl3", .flags = OWN_MODEL }, /* his spin, a whirlwind */
  { "Si103", { IDLE("Sd4aV"), RUN("Si20V"), JUMP("Si50V:0-12"), FALL("Si50V:12-12"), SPIN("Si60V"),
    DEATH("Sd4aV:0-0") } }, /* coco: hands on hips, her walk, a hop and a twirl; still as she dies */
  { "FC103", { IDLE("FC10V:48-109"), RUN("FC10V:0-47"), SPIN("FC10V:100-104") } },
  /* fake crash: his dance's shuffle, arm waving, and arms held out */
  { "Co1F3", { IDLE("Cs2FV"), RUN("Cs2FV"), SPIN("Co1FV") }, .size = 110 }, /* cortex */
  { "NT143", { IDLE("Nn54V"), RUN("Nnp4V"), SPIN("Nn84V:0-24"), DEATH("Nna4V") }, .size = 70 }, /* n. tropy */
  { "Ne553", { IDLE("Ne55V"), RUN("Ne55V") }, .size = 85 }, /* n. gin, in his seat */
  { "Di133", { IDLE("DS13V"), RUN("DS23V"), JUMP("Dip3V"), FALL("Dip3V:11-11"), SPIN("Dio3V") },
    .size = 75 }, /* dingodile */
  { "TT163", { IDLE("Tj76V"), RUN("Tj26V", "Tj36V", "Tj46V"), JUMP("Tj36V:12-22"), FALL("Tj36V:22-22"),
    SPIN("Tjb6V"), DEATH("Tj16V") }, .size = 55, .flags = LOW_LEAPS }, /* tiny: he only leaps here too */
  { "UC173", { IDLE("UC17V"), RUN("UC17V") }, .size = 35, .float_percent = 40 }, /* uka uka */
  { "Ts1a3", { IDLE("Ti6aV"), RUN("Ti1aV"), SPIN("Ti2aV"), DEATH("Ti4aV:4-4") } }, /* pura */
  { "BR1E3", { IDLE("BR2EV"), RUN("BR1EV"), SPIN("BR3EV") }, .size = 150, .flags = KEPT_ABOVE_FLOOR }, /* polar */
  { "Dc1c3", { IDLE("Dc8cV"), RUN("Dc9cV"), SPIN("Dc7cV"), DEATH("Dc3cV") }, .flags = KEPT_ABOVE_FLOOR }, /* baby t */

  { "WA1f3", { IDLE("WA1fV"), RUN("WA1fV"), SPIN("WA4fV") }, .size = 70 }, /* the wizard */
  { "Kn103", { IDLE("Kn10V"), RUN("Kn10V"), SPIN("Kn20V", "Kn30V"), DEATH("Kn40V") }, .size = 75 }, /* the knight */
  { "Frob3", { IDLE("FrobV:0-0"), RUN("FrobV:10-28"), JUMP("Fd6bV"), FALL("Fd6bV:4-4"),
    SPIN("FrobV:10-28") } }, /* the frog: it sits still for the rest of FrobV */
  { "Fr2b3", { IDLE("Fd7bV"), RUN("Fd7bV") }, .size = 80 }, /* the frog prince */
  { "Goa03", { IDLE("Goa0V:0-0"), RUN("Goa0V"), SPIN("Go30V") }, .size = 33 }, /* the goat */
  { "CRDb3", { IDLE("CRDbV:0-0"), RUN("CRDbV") } }, /* the chicken */
  { "Gu1a3", { IDLE("Gu1aV:0-0"), RUN("Gu1aV:28-40", "Gu1aV:40-28"), SPIN("Gu1aV") }, .size = 72 }, /* the guard */
  { "Stua3", { IDLE("StuaV"), RUN("StuaV") }, .size = 75 }, /* the bricklayer */
  { "Wa103", { IDLE("Wa10V:0-0"), RUN("Wa10V") }, .size = 80 }, /* the water carrier */
  { "Sw1m3", { IDLE("Sw1mV:0-0"), RUN("Sw1mV:0-0"), SPIN("Sw1mV:20-50") }, .size = 75 }, /* the swordsman */
  { "Guam3", { IDLE("Gu6mV"), RUN("Gu3mV"), SPIN("Gu1mV") }, .size = 75 }, /* the scimitar guard */
  { "Giab3", { IDLE("GiabV:0-0"), RUN("GiabV:0-0"), SPIN("GiabV") }, .size = 60 }, /* the giant with a club */
  { "VA1m3", { IDLE("VA1mV"), RUN("VA1mV") }, .size = 60, .flags = CENTRED }, /* the vase carrier */
  { "VA2m3", { IDLE("VA4mV"), RUN("VA4mV") } }, /* the vase monkey, his vases broken */
  { "Scom3", { IDLE("ScomV:0-0"), RUN("ScomV") }, .flags = KEPT_ABOVE_FLOOR }, /* the scorpion */
  { "SwAi3", { IDLE("SA2iV"), RUN("SA2iV"), SPIN("SA1iV") }, .size = 75 }, /* the egyptian lab assistant */
  { "Mu1A3", { IDLE("Mu1AV:0-0"), RUN("Mu1AV"), SPIN("Mu2AV") }, .size = 75 }, /* the mummy */
  { "Ga1A3", { IDLE("Ga1AV"), RUN("Ga1AV") }, .size = 60 }, /* the mummy in a spiked tomb */
  { "CbrA3", { IDLE("Cb1AV:36-48", "Cb1AV:48-36"), RUN("Cb1AV:36-48", "Cb1AV:48-36") },
    .size = 60, .turn = 2*STANDIN_QUARTER_TURN, .flags = CENTRED }, /* the cobra, reared up: it circles as it slithers */
  { "CroA3", .size = 60, .turn = STANDIN_QUARTER_TURN }, /* the crocodile: its one animation leaps right over */
  { "TSw63", { IDLE("TS36V"), RUN("TSw6V"), SPIN("TS26V") }, .size = 75, .flags = KEPT_ABOVE_FLOOR }, /* the lion */
  { "Tctc3", { IDLE("TS4cV:0-0"), RUN("TctcV"), SPIN("TS7cV") },
    .size = 45, .flags = KEPT_ABOVE_FLOOR }, /* the triceratops */
  { "Pt1C3", { IDLE("Pt2CV"), RUN("Pt2CV") }, .size = 55, .float_percent = 30 }, /* the pterodactyl */
  { "De2c3", { IDLE("De3cV:0-0"), RUN("De3cV") } }, /* the dinosaur egg */
  { "Shae3", { IDLE("Sh1eV"), RUN("Sh1eV"), SPIN("Sh2eV") }, .size = 80, .float_percent = 15 }, /* the shark */
  { "Eele3", { IDLE("Ee1eV:70-99"), RUN("Ee1eV:70-99"), SPIN("Ee1eV:14-56") },
    .size = 160, .float_percent = 30 }, /* the eel */
  { "Pufe3", { IDLE("Pu1eV"), RUN("Pu1eV"), SPIN("Pu3eV") }, .size = 150, .float_percent = 40 }, /* the pufferfish */
  { "Bf2b3", { IDLE("Bf2bV"), RUN("Bf2bV") }, .size = 300, .pace = 2, .float_percent = 60 }, /* the butterfly */
  { "Me1r3", { IDLE("Me2rV:0-0"), RUN("Me2rV"), SPIN("Me4rV") }, .size = 45 }, /* the robot */
  { "Uf1r3", { IDLE("Uf1rV"), RUN("Uf1rV") }, .float_percent = 50, .bob_percent = 8 }, /* the flying saucer */
  { "Cp1k3", { IDLE("Cp1kV"), RUN("Cp1kV") }, .size = 60 }, /* the police car */

  { "WD103", .float_percent = 55, .bob_percent = 8 },
  { "Cry13", .size = 60, .float_percent = 30, .bob_percent = 8 },

  /* crates: each loops its own animation */
  { "BT10G", EVERY_MOVE("BT10V", "BT40V", "BT30V", "BT20V"), .pace = 30 }, /* tnt: a number a second, as the game's */
  { "BT20G", .flags = OWN_MODEL }, { "BT30G", .flags = OWN_MODEL }, { "BT40G", .flags = OWN_MODEL }, /* its numbers */
  { "BF10G", EVERY_MOVE("BF10V") }, /* bounce */
  { "BS10G", EVERY_MOVE("BS10V") }, /* arrow */
  { "BA10G", EVERY_MOVE("BA10V") }, /* iron ! */

  /* aku aku and the pickups, floating as they do in the levels */
  { "WD10G", .float_percent = 55, .bob_percent = 8 }, /* aku aku, by crash's head */
  { "Gc10G", .float_percent = 40 }, { "Ge10G", .float_percent = 40 }, { "Ge20G", .float_percent = 40 },
  { "Ge30G", .float_percent = 40 }, { "Ge40G", .float_percent = 40 }, { "Ge50G", .float_percent = 40 },
  { "Ge60G", .float_percent = 40 }, { "Gk10G", .float_percent = 40 }, /* the gems and the key */
  { "FruiC", .float_percent = 60 }, /* the fruit, lives and tokens: sprites drawn about their middle */
};

static const model_profile *Profile(const char *model) {
  size_t i;

  for (i=0;i<sizeof(profiles)/sizeof(profiles[0]);i++) {
    if (SDL_strcmp(profiles[i].model, model) == 0) { return &profiles[i]; }
  }
  return 0;
}

static int HasFlag(const char *model, int flag) {
  const model_profile *profile;

  profile = Profile(model);
  return profile && (profile->flags & flag);
}

/* how far a model or sprite floats above the floor, in world units */
int32_t StandInFloatHeightY(const char *model) {
  const model_profile *profile;

  if (!(profile = Profile(model))) { return 0; }
  return (int32_t)RoundedDiv((int64_t)STANDIN_CRASH_HEIGHT_Y * profile->float_percent, 100);
}

#define SPRITE_HALF_HEIGHT_PERCENT 25 /* of crash's height, the fruit, lives and tokens reach below their middle */

/* how far a sprite's lowest point floats above the floor, in world units: it's drawn about its middle */
int32_t StandInSpriteFloatY(const char *code) {
  return StandInFloatHeightY(code) - STANDIN_CRASH_HEIGHT_Y * SPRITE_HALF_HEIGHT_PERCENT / 100;
}

#define CRASH_SPIN_ANIM "WiBlV" /* his spin, without its end */

int StandInCrashSpins(const char *crash_anim) {
  return SDL_strncmp(crash_anim, CRASH_SPIN_ANIM, strlen(CRASH_SPIN_ANIM)) == 0;
}

/* how far round a sprite is turned from facing the camera: once round over crash's spin, else not at all */
uint32_t StandInSpriteTurn(const char *crash_anim, int crash_frame, int crash_frames) {
  if (!StandInCrashSpins(crash_anim)) { return 0; }
  return (uint32_t)crash_frame * 4 * STANDIN_QUARTER_TURN / crash_frames;
}

static uint32_t TurnedBy(uint32_t frame, int32_t part, uint32_t frames) {
  uint64_t parts;

  parts = (uint64_t)(frame % frames) * STANDIN_PART_ONE + part;
  return (uint32_t)(parts * 4 * STANDIN_QUARTER_TURN / ((uint64_t)frames * STANDIN_PART_ONE));
}

int StandInSpins(const char *model) {
  return HasFlag(model, SPINS);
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

static void LowestAndHighest(const svtx_frame *pose, int32_t *low, int32_t *high) {
  int32_t at[3];
  int v;

  *low = INT32_MAX;
  *high = INT32_MIN;
  for (v=0;v<(int)pose->length;v++) {
    StandInAbsolute(pose, v, at);
    *low = SDL_min(*low, at[1]);
    *high = SDL_max(*high, at[1]);
  }
}

int32_t StandInMiddleY(const svtx_frame *pose) {
  int32_t low, high;

  if (!pose->length) { return pose->y; }
  LowestAndHighest(pose, &low, &high);
  return (low + high) / 2;
}

int32_t StandInHeightY(const svtx_frame *pose, int32_t model_scale) {
  int32_t low, high;

  if (!pose->length) { return 0; }
  LowestAndHighest(pose, &low, &high);
  return (high - low) * model_scale / STANDIN_WORLD_UNIT;
}

/* the highest point of pose near its middle, above the floor: a raised arm or a staff can be higher. of all of it,
   if nothing's near its middle */
int32_t StandInSeatY(const svtx_frame *pose, int32_t model_scale) {
  int32_t at[3], reach, highest, seat;
  int v;

  if (!pose->length) { return 0; }
  reach = STANDIN_SEAT_REACH * STANDIN_WORLD_UNIT / model_scale;
  highest = seat = INT32_MIN;
  for (v=0;v<(int)pose->length;v++) {
    StandInAbsolute(pose, v, at);
    highest = SDL_max(highest, at[1]);
    if (abs(at[0]) <= reach && abs(at[2]) <= reach) { seat = SDL_max(seat, at[1]); }
  }
  return (seat == INT32_MIN ? highest : seat) * model_scale / STANDIN_WORLD_UNIT;
}

/* what a rider's poses rest on what carries it by: a flapping wing goes far below its first pose, or far above */
int32_t StandInRestY(const svtx_frame *const *poses, int count, int32_t model_scale) {
  int32_t low, high;
  int64_t sum;
  int i;

  for (i=0, sum=0;i<count;i++) {
    LowestAndHighest(poses[i], &low, &high);
    sum += low;
  }
  return (int32_t)(sum * model_scale / STANDIN_WORLD_UNIT / count);
}

int32_t StandInAtScale(int32_t world_y, int32_t object_scale) {
  return (int32_t)((int64_t)world_y * abs(object_scale) / STANDIN_OBJECT_SCALE);
}

/* a spinning model turns about its middle, lifted spin_lift above the floor */
int32_t StandInTopY(int32_t height, int32_t float_y, int32_t spin_lift) {
  if (!spin_lift) { return float_y + height; }
  return spin_lift + height/2;
}

/* above the floor, in world units: a spinning model turns about its middle */
int32_t StandInModelMiddleY(int32_t top, int32_t float_y, int32_t spin_lift) {
  if (spin_lift) { return spin_lift; }
  return (top + float_y) / 2;
}

int32_t StandInHeadHeightLiftY(int32_t top) {
  return SDL_max(0, STANDIN_CRASH_HEIGHT_Y - top);
}

/* how far a spinning model, turning about its middle, is lifted when drawn, in world units: clear of the floor by
   half its height (half_height of its units at model_scale), and floating 30% of crash's height above it */
int32_t StandInSpinLiftY(int32_t half_height, int32_t model_scale) {
  return half_height * model_scale / STANDIN_WORLD_UNIT
    + STANDIN_CRASH_HEIGHT_Y * STANDIN_SPIN_FLOAT_PERCENT / 100;
}

/* how far a model is bobbed up (or down) frame frames in, in world units */
int32_t StandInBobY(const char *model, uint32_t frame, int32_t part) {
  const model_profile *profile;
  double height, through;

  if (!(profile = Profile(model)) || !profile->bob_percent) { return 0; }
  height = (double)STANDIN_CRASH_HEIGHT * STANDIN_CRASH_SCALE * profile->bob_percent / (100.0 * STANDIN_WORLD_UNIT);
  through = ((frame % STANDIN_BOB_FRAMES) + (double)part / STANDIN_PART_ONE) / STANDIN_BOB_FRAMES;
  return (int32_t)SDL_floor(height * SDL_sin(2 * 3.14159265358979323846 * through) + 0.5);
}

/* how far a model floats above the floor, in its units at model_scale */
int32_t StandInFloatY(const char *model, int32_t model_scale) {
  const model_profile *profile;

  if (!(profile = Profile(model))) { return 0; }
  return (int32_t)RoundedDiv((int64_t)STANDIN_CRASH_HEIGHT * STANDIN_CRASH_SCALE * profile->float_percent,
    100LL * model_scale);
}

/* how far to move a listed model across (dx) and along (dz) to put its standing pose's middle over crash; 0 for one
   that isn't listed */
int StandInCentreShift(const char *model, const svtx_frame *pose, int32_t *dx, int32_t *dz) {
  int32_t at[3], low[2], high[2];
  int v;

  if (!HasFlag(model, CENTRED) || !pose->length) { return 0; }
  low[0] = low[1] = INT32_MAX;
  high[0] = high[1] = INT32_MIN;
  for (v=0;v<(int)pose->length;v++) {
    StandInAbsolute(pose, v, at);
    low[0] = SDL_min(low[0], at[0]); high[0] = SDL_max(high[0], at[0]);
    low[1] = SDL_min(low[1], at[2]); high[1] = SDL_max(high[1], at[2]);
  }
  *dx = -(low[0] + high[0]) / 2;
  *dz = -(low[1] + high[1]) / 2;
  return 1;
}

int StandInLeapsLow(const char *model) {
  return HasFlag(model, LOW_LEAPS);
}

int StandInKeptAboveFloor(const char *model) {
  return HasFlag(model, KEPT_ABOVE_FLOOR);
}

int StandInIsAnim(const entry *en) {
  return en->magic == MAGIC_ENTRY && en->item_count > 0
    && (en->type == STANDIN_ANIM_TYPE || en->type == STANDIN_COLOURED_ANIM_TYPE);
}

/* whether the animation at offset in the page draws its first frame with model */
static const entry *DrawnWith(const page *pg, uint32_t idx, eid_t model) {
  const entry *en;
  size_t frame_at;

  en = BorrowPageEntry(pg, idx, sizeof(entry) + sizeof(uint32_t));
  if (!en || !StandInIsAnim(en)) { return 0; }
  frame_at = (size_t)pg->entry_offsets[idx] + en->item_offsets[0];
  if (frame_at > BorrowPageBytes(pg) - sizeof(svtx_frame)) { return 0; }
  return ((const svtx_frame*)((const uint8_t*)pg + frame_at))->tgeo == model ? en : 0;
}

/* the animations in a level's pages drawn with model, in the order found, up to most */
int StandInModelAnims(uint8_t *pages, size_t size, eid_t model, eid_t *anims, int most) {
  const entry *en;
  const page *pg;
  size_t at;
  uint32_t i;
  int count;

  count = 0;
  for (at=0;(pg = BorrowNextPage(pages, size, &at));) {
    if (!BorrowIsEntryPage(pg)) { continue; }
    for (i=0;i<pg->entry_count && i<PAGE_ENTRIES_MAX && count<most;i++) {
      if ((en = DrawnWith(pg, i, model)))
        anims[count++] = en->eid;
    }
  }
  return count;
}

typedef struct {
  const char *name_prefix;
  int move;
} crash_move;

/*
 * his animations by name, as replays show them: WiS (standing), WiI (looking round at the start),
 * WiFrV (a fidget), WiC0V (landing) and Ww10V (warping in) are idle, as is anything not here
 */
static const crash_move crash_moves[] = {
  { "WiWaV", STANDIN_MOVE_RUN },
  { "WH1hV", STANDIN_MOVE_RUN }, /* riding the hog */
  { "WH2hV", STANDIN_MOVE_RUN },
  { "WiJuV", STANDIN_MOVE_JUMP },
  { "WiJSV", STANDIN_MOVE_JUMP },
  { "WiF1V", STANDIN_MOVE_FALL },
  { "WiF2V", STANDIN_MOVE_FALL },
  { CRASH_SPIN_ANIM, STANDIN_MOVE_SPIN },
  { "WiGSV", STANDIN_MOVE_SPIN }, /* a spin's end */
  { "WiK",   STANDIN_MOVE_DEATH }, /* killed */
  { "WiD",   STANDIN_MOVE_DEATH },
  { "WHahV", STANDIN_MOVE_DEATH }, /* on the hog */
  { "WHbhV", STANDIN_MOVE_DEATH },
  { "WF",    STANDIN_MOVE_DEATH }, /* his deaths drawn with other models: burnt, drowned and so on */
  { "WT",    STANDIN_MOVE_DEATH },
  { "WW",    STANDIN_MOVE_DEATH },
  { "WS",    STANDIN_MOVE_DEATH },
};

int StandInCrashMove(const char *crash_anim) {
  size_t i;

  for (i=0;i<sizeof(crash_moves)/sizeof(crash_moves[0]);i++) {
    if (SDL_strncmp(crash_anim, crash_moves[i].name_prefix, strlen(crash_moves[i].name_prefix)) == 0)
      return crash_moves[i].move;
  }
  return STANDIN_MOVE_IDLE;
}

/* whatever carries it does the running */
int StandInRiderMove(const char *crash_anim) {
  int move;

  move = StandInCrashMove(crash_anim);
  return move == STANDIN_MOVE_RUN ? STANDIN_MOVE_IDLE : move;
}

static const move_anims *MoveAnims(const model_moves *moves, int move) {
  switch (move) {
  case STANDIN_MOVE_RUN:   return &moves->run;
  case STANDIN_MOVE_JUMP:  return &moves->jump;
  case STANDIN_MOVE_FALL:  return &moves->fall;
  case STANDIN_MOVE_SPIN:  return &moves->spin;
  case STANDIN_MOVE_DEATH: return &moves->death;
  }
  return &moves->idle;
}

/* the character's step'th animation for a move of crash's; 0 past the last, or for a model with no table */
const char *StandInCharacterAnim(const char *model, int move, int step) {
  const model_profile *profile;

  if (move < 0 || move >= STANDIN_MOVE_COUNT || step < 0 || step >= STANDIN_RUN_MAX) { return 0; }
  profile = Profile(model);
  return profile ? (*MoveAnims(&profile->moves, move))[step] : 0;
}

static int RunFrames(const int *counts, int run_length) {
  int i, total;

  for (i=0, total=0;i<run_length;i++)
    total += counts[i];
  return total;
}

/* the animation of a run that at, a frame of the whole run, falls in; at is made that animation's */
static int StepAt(const int *counts, int run_length, int *at) {
  int step;

  for (step=0;step<run_length-1 && *at>=counts[step];step++)
    *at -= counts[step];
  return step;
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
  *step = StepAt(counts, run_length, &at);
  return at;
}

int StandInModelPace(const char *model) {
  const model_profile *profile;

  profile = Profile(model);
  return profile && profile->pace ? profile->pace : 1;
}

int StandInDrawnWithOwnModel(const char *model) {
  return HasFlag(model, OWN_MODEL);
}

int StandInModelSize(const char *model) {
  const model_profile *profile;

  profile = Profile(model);
  return profile && profile->size ? profile->size : 100;
}

uint32_t StandInModelTurn(const char *model) {
  const model_profile *profile;

  profile = Profile(model);
  return profile ? profile->turn : 0;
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

/* the item of the run's step'th animation a move shows: its frame (StandInMoveFrame) counted from its first */
int StandInShownItem(int move, int crash_frame, int crash_count, const standin_run *run, uint32_t frames,
  int *step) {
  int at;

  at = StandInMoveFrame(move, crash_frame, crash_count, run->counts, run->length, frames, step);
  return run->firsts[*step] + run->steps[*step]*at;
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

/* named for its game when it was converted (SequelModelName) */
static int IsSequelModel(const char *model) {
  char game;

  game = strlen(model) == STANDIN_NAME_LENGTH ? model[STANDIN_NAME_LENGTH - 1] : 0;
  return game == '0' + STANDIN_CRASH_2 || game == '0' + STANDIN_CRASH_3;
}

/*
 * the move a move is timed as (StandInMoveFrame): the idle, for one playing just the idle's
 * animations, so it carries on at the idle's pace (cortex's one animation sped up as he walked,
 * following crash's run), or for a crash 2 or 3 model's run, as most are longer than crash's
 * stride and would skip frames following it; else itself, following crash
 */
int StandInTimedMove(const char *model, int move) {
  if (SameRun(model, move, STANDIN_MOVE_IDLE)) { return STANDIN_MOVE_IDLE; }
  if (move == STANDIN_MOVE_RUN && IsSequelModel(model)) { return STANDIN_MOVE_IDLE; }
  return move;
}

/* 0 for one with none, or the same as its jump, which holds its end as it falls */
int StandInHasOwnFall(const char *model) {
  return StandInCharacterAnim(model, STANDIN_MOVE_FALL, 0) && !SameRun(model, STANDIN_MOVE_FALL, STANDIN_MOVE_JUMP);
}

#define CRASH_LAND_ANIM "WiC0V"

/* crash braces to land while he's still falling, which would stand a model up in the air */
int StandInMoveInAir(const char *model, int move, const char *crash_anim, int on_floor) {
  if (!on_floor && SDL_strcmp(crash_anim, CRASH_LAND_ANIM) == 0) { move = STANDIN_MOVE_FALL; }
  return move == STANDIN_MOVE_FALL && !StandInHasOwnFall(model) ? STANDIN_MOVE_JUMP : move;
}

/* crash's animations hold and repeat frames, so a model following them hangs, then hurries; not as he runs */
int StandInHasOwnClock(const char *model, int move) {
  return move != STANDIN_MOVE_RUN && StandInTimedMove(model, move) != STANDIN_MOVE_IDLE;
}

/* rising is whether crash is on his way up: a bounce, as he turns from falling, starts his jump afresh */
void StandInClockTick(standin_clock *clock, int move, int rising, uint32_t now) {
  if (move == STANDIN_MOVE_FALL) { move = STANDIN_MOVE_JUMP; }
  if (move != clock->move || (move == STANDIN_MOVE_JUMP && rising && !clock->rising)) {
    clock->move = move;
    clock->at = 0;
    clock->sprang = rising;
  } else if (now != clock->now)
    clock->at++;
  clock->rising = rising;
  clock->now = now;
}

int StandInOnceFrame(int at, int frames) {
  return SDL_min(at, frames - 1);
}

/* the jump, if he sprang, then the fall: crash shows either first (his run's jump starts with his fall) */
int StandInAirFrame(const standin_clock *clock, int jump_frames, int fall_frames, int *move) {
  int fallen;

  fallen = clock->sprang ? clock->at - jump_frames : clock->at;
  *move = fall_frames && fallen >= 0 ? STANDIN_MOVE_FALL : STANDIN_MOVE_JUMP;
  if (*move == STANDIN_MOVE_FALL) { return StandInOnceFrame(fallen, fall_frames); }
  return StandInOnceFrame(clock->at, jump_frames);
}

#define CRASH_SPIN_FRAMES 17 /* how long crash's spin lasts, in game frames */

/* round and round; one longer than crash's hurried to be done in his */
int StandInSpinFrame(int at, int frames) {
  if (frames <= CRASH_SPIN_FRAMES) { return at % frames; }
  return at % CRASH_SPIN_FRAMES * frames / CRASH_SPIN_FRAMES;
}

int StandInRunLength(const standin_run *run) {
  return RunFrames(run->counts, run->length);
}

int StandInRunItem(const standin_run *run, int at, int *step) {
  *step = StepAt(run->counts, run->length, &at);
  return run->firsts[*step] + run->steps[*step]*at;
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

