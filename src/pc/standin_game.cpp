/*
 * stand-ins in the game: borrowing a player's model and drawing it. see standin.h
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <SDL2/SDL.h>
#include "standin.h"
#include "ride.h"
#include "borrow.h"
#include "coop.h"
#include "coop_respawn.h"
#include "sequel_convert.h"
#include "jumpbits.h"
#include "gfx.h"
#include "settings.h"
#include "slide_game.h"
#include "formats/svtx.h"

extern int frames_elapsed;
extern int paused;
extern page_struct texture_pages[NS_TEXTURE_PAGE_COUNT];

/* a model of the character's other than the one chosen, whose animations its moves name (papu papu's are spread over
   three) */
typedef struct {
  entry *model;
  entry *linked;         /* linked to this level's pages, as the chosen model is */
  nsd_pte pte;           /* its animations' frames find it by this */
} other_model;

#define OTHER_MODELS_MAX 3

typedef struct {
  player_model read_for; /* the setting it was borrowed for */
  int tried;
  entry *anim;           /* 0 if it couldn't be borrowed */
  entry *model;          /* as read: its texture pages still named, its items still offsets */
  entry *linked;         /* the model, its textures linked to this level's pages; 0 if it hasn't them all */
  int link_tried;        /* in this level */
  nsd_pte pte;           /* the anim's frames find the linked model by it */
  entry *code;           /* a sprite's object code, from its level */
  gool_sprite_anim *sprite; /* the sprite, in code; 0 for a model, or if it couldn't be found */
  int sprite_ready;      /* its texture page is in this level */
  tpage *pages[STANDIN_PAGES_MAX]; /* the model's texture pages, from its level */
  nsd_pte page_ptes[STANDIN_PAGES_MAX]; /* each found by its own, in a slot of a level without it */
  int page_count;
  entry *anims[STANDIN_ANIMS_MAX]; /* every animation drawn with its model in its level, for its moves */
  int anim_count;
  other_model others[OTHER_MODELS_MAX];
  int other_count;
  int32_t lift;          /* a spinning model's, turning about its middle, in world units (StandInSpinLiftY) */
  int32_t top;           /* its standing pose's highest point above the floor, in world units (StandInTopY) */
  int32_t rest;          /* where it rests on what carries it, above its own floor in world units (StandInRestY) */
  standin_clock clock;
} stand_in;

#define REST_POSES_MAX 512

#define CRASH_GHOST    SETTINGS_PLAYER_COUNT /* the stand-in either player's ghost is, if he plays as crash */
#define CRASH_SLIDE    (SETTINGS_PLAYER_COUNT + 1) /* and is as he slides */
#define STANDIN_COUNT  (SETTINGS_PLAYER_COUNT + 2)

static stand_in stand_ins[STANDIN_COUNT];
static int32_t drawn_part = STANDIN_PART_ONE; /* how far from the last game frame to this one a frame is drawn */

/* a frame drawn between game frames is part of the way from the last to this one: a spin or bob moves smoothly */
void StandInDrawPart(int32_t part) {
  drawn_part = part;
}

/* the game frame drawn and how far into it, a part of the way from the one before */
static uint32_t DrawnFrame(int32_t *part) {
  if (drawn_part >= STANDIN_PART_ONE || frames_elapsed == 0) {
    *part = 0;
    return frames_elapsed;
  }
  *part = drawn_part;
  return frames_elapsed - 1;
}

static int IsBorrowedSlot(page_struct *slot) {
  return slot->state == BORROW_TEXTURE_SLOT_STATE;
}

static int HoldsPageOf(page_struct *slot, stand_in *s) {
  int i;

  for (i=0;i<s->page_count;i++) {
    if (slot->page_ptr == (page*)s->pages[i]) { return 1; }
  }
  return 0;
}

/* its pages are about to be freed, so no slot may show them */
static void GiveBackSlots(stand_in *s) {
  int i;

  for (i=0;i<NS_TEXTURE_PAGE_COUNT;i++) {
    if (!IsBorrowedSlot(&texture_pages[i]) || !HoldsPageOf(&texture_pages[i], s)) { continue; }
    texture_pages[i].state = BORROW_TEXTURE_SLOT_FREE;
    texture_pages[i].eid = EID_NONE;
  }
}

static void Forget(stand_in *s) {
  int i;

  GiveBackSlots(s);
  for (i=0;i<s->page_count;i++)
    free(s->pages[i]);
  for (i=0;i<s->anim_count;i++)
    free(s->anims[i]);
  free(s->code);
  free(s->anim);
  free(s->model);
  free(s->linked);
  for (i=0;i<s->other_count;i++) {
    free(s->others[i].model);
    free(s->others[i].linked);
  }
  memset(s, 0, sizeof(*s));
}

static svtx_frame *FirstFrame(entry *anim) {
  return (svtx_frame*)anim->items[0];
}

static void Close(stand_in *s) {
  entry *closed;

  closed = StandInClosedModel(s->model, FirstFrame(s->anim));
  if (!closed) { return; }
  free(s->model);
  s->model = closed;
}

static nsd_pte *NoPage(eid_t tpage) {
  return 0;
}

static int PageKept(stand_in *s, eid_t name) {
  int i;

  for (i=0;i<s->page_count;i++) {
    if (s->pages[i]->eid == name) { return 1; }
  }
  return 0;
}

/* copies of every texture page a model (as read) names, for a level that hasn't them */
static void ReadPagesOf(stand_in *s, entry *model, uint8_t *pages, size_t size) {
  eid_t names[STANDIN_PAGES_MAX];
  tpage *found;
  int i, count;

  count = StandInMissingPages((tgeo_header*)((uint8_t*)model + model->item_offsets[0]), NoPage, names);
  for (i=0;i<count && s->page_count<STANDIN_PAGES_MAX;i++) {
    if (PageKept(s, names[i])) { continue; }
    found = BorrowFindTexturePage(pages, size, names[i]);
    if (!found || !(s->pages[s->page_count] = (tpage*)malloc(PAGE_SIZE))) { continue; }
    memcpy(s->pages[s->page_count++], found, PAGE_SIZE);
  }
}

static void ReadPages(stand_in *s, uint8_t *pages, size_t size) {
  ReadPagesOf(s, s->model, pages, size);
}

static void KeepPage(stand_in *s, uint8_t *pages, size_t size, eid_t name) {
  tpage *found;

  found = BorrowFindTexturePage(pages, size, name);
  if (!found || s->page_count == STANDIN_PAGES_MAX) { return; }
  if (!(s->pages[s->page_count] = (tpage*)malloc(PAGE_SIZE))) { return; }
  memcpy(s->pages[s->page_count++], found, PAGE_SIZE);
}


static void ReadSprite(stand_in *s, const player_model *model, uint8_t *pages, size_t size) {
  entry *code;

  code = BorrowEntry(pages, size, NSStringToEID(model->anim));
  if (!code) { return; }
  s->code = code;
  BorrowItemsToPointers(code);
  s->sprite = StandInCodeSprite(code, model->sprite);
  if (s->sprite)
    KeepPage(s, pages, size, s->sprite->tpage);
}

static int HasAnim(stand_in *s, eid_t name) {
  int i;

  for (i=0;i<s->anim_count;i++) {
    if (s->anims[i]->eid == name) { return 1; }
  }
  return 0;
}

static void PointFrames(entry *anim, nsd_pte *pte) {
  int i;

  for (i=0;i<anim->item_count;i++)
    ((svtx_frame*)anim->items[i])->tgeo = (eid_t)pte;
}

/*
 * the entry an animation drawn with frame's model finds it by: the chosen model's, or another of the character's,
 * read now if need be, and closed like the chosen one (the tnt crate's numbers have no back)
 */
static nsd_pte *ModelPte(stand_in *s, const svtx_frame *frame, uint8_t *pages, size_t size) {
  other_model *other;
  entry *closed;
  eid_t model;
  int i;

  model = frame->tgeo;
  if (model == s->model->eid) { return &s->pte; }
  for (i=0;i<s->other_count;i++) {
    if (s->others[i].model->eid == model) { return &s->others[i].pte; }
  }
  if (s->other_count == OTHER_MODELS_MAX) { return 0; }
  other = &s->others[s->other_count];
  if (!(other->model = BorrowEntry(pages, size, model))) { return 0; }
  if ((closed = StandInClosedModel(other->model, frame))) {
    free(other->model);
    other->model = closed;
  }
  ReadPagesOf(s, other->model, pages, size);
  s->other_count++;
  return &other->pte;
}

static standin_mesh MeshOf(entry *model) {
  standin_mesh mesh;

  mesh.polys = (tgeo_polygon*)((uint8_t*)model + model->item_offsets[1]);
  mesh.count = ((tgeo_header*)((uint8_t*)model + model->item_offsets[0]))->poly_count;
  return mesh;
}

static uint32_t retargeted_words[STANDIN_FRAME_WORDS];

static int RetargetFrame(stand_in *s, svtx_frame *frame, entry *model, int shift, svtx_frame *retargeted) {
  return frame->length >= FirstFrame(s->anim)->length
    && StandInRetargetFrame(MeshOf(s->model), MeshOf(model), shift, FirstFrame(s->anim), frame, retargeted);
}

/* every frame or none: each is tried before any is changed */
static int Retarget(stand_in *s, entry *anim, entry *model, int shift) {
  svtx_frame *frame, *retargeted;
  int i;

  retargeted = (svtx_frame*)retargeted_words;
  for (i=0;i<anim->item_count;i++) {
    if (!RetargetFrame(s, (svtx_frame*)anim->items[i], model, shift, retargeted)) { return 0; }
  }
  for (i=0;i<anim->item_count;i++) {
    frame = (svtx_frame*)anim->items[i];
    RetargetFrame(s, frame, model, shift, retargeted);
    memcpy(frame, retargeted, sizeof(svtx_frame) + retargeted->length*sizeof(svtx_vertex));
  }
  return 1;
}

/*
 * anim, of another of the character's models with the chosen one's mesh, made the chosen one's, so that what the
 * other model has of its own doesn't show (papu papu's walk's model has a hole in his back). 0 if it hasn't the
 * mesh; its frames are untouched then
 */
static int Retargeted(stand_in *s, entry *anim, uint8_t *pages, size_t size) {
  entry *model;
  int shift, retargeted;

  if (StandInDrawnWithOwnModel(NSEIDToString(FirstFrame(anim)->tgeo))) { return 0; }
  if (!(model = BorrowEntry(pages, size, FirstFrame(anim)->tgeo))) { return 0; }
  retargeted = StandInMeshShift(MeshOf(s->model), MeshOf(model), &shift) && Retarget(s, anim, model, shift);
  free(model);
  return retargeted;
}

/* the animations its character's moves name that aren't drawn with its model: retargeted onto it, else drawn with
   its other models */
static void ReadCharacterAnims(stand_in *s, uint8_t *pages, size_t size) {
  char names[STANDIN_CHARACTER_ANIMS_MAX][STANDIN_NAME_LENGTH+1];
  entry *anim;
  nsd_pte *pte;
  int i, count;

  count = StandInCharacterAnims(NSEIDToString(s->model->eid), names);
  for (i=0;i<count && s->anim_count<STANDIN_ANIMS_MAX;i++) {
    if (HasAnim(s, NSStringToEID(names[i]))) { continue; }
    if (!(anim = BorrowEntry(pages, size, NSStringToEID(names[i])))) { continue; }
    BorrowItemsToPointers(anim);
    if (FirstFrame(anim)->tgeo != s->model->eid && Retargeted(s, anim, pages, size)) {
      pte = &s->pte;
    } else if (!(pte = ModelPte(s, FirstFrame(anim), pages, size))) {
      free(anim);
      continue;
    }
    PointFrames(anim, pte);
    s->anims[s->anim_count++] = anim;
  }
}

static svtx_frame *FrameOf(stand_in *s, const char *spec) {
  char name[STANDIN_NAME_LENGTH+1];
  int i, first, step;

  StandInAnimName(spec, name);
  for (i=0;i<s->anim_count;i++) {
    if (s->anims[i]->eid != NSStringToEID(name)) { continue; }
    StandInAnimFrames(spec, s->anims[i]->item_count, &first, &step);
    return (svtx_frame*)s->anims[i]->items[first];
  }
  return 0;
}

/* a walk built from pose, as an animation of its own, all in one block like a borrowed one */
static entry *BuiltWalk(stand_in *s, eid_t name, svtx_frame *pose) {
  size_t head, frame_size;
  entry *walk;
  int i;

  head = sizeof(entry) + STANDIN_WALK_STEPS*sizeof(uint8_t*);
  frame_size = (sizeof(svtx_frame) + pose->length*sizeof(svtx_vertex) + 3) & ~(size_t)3;
  walk = (entry*)malloc(head + STANDIN_WALK_STEPS*frame_size);
  if (!walk) { return 0; }
  *walk = *s->anim;
  walk->eid = name;
  walk->item_count = STANDIN_WALK_STEPS;
  for (i=0;i<STANDIN_WALK_STEPS;i++) {
    walk->items[i] = (uint8_t*)walk + head + i*frame_size;
    if (!StandInWalkFrame(MeshOf(s->model), pose, i, (svtx_frame*)walk->items[i])) {
      free(walk);
      return 0;
    }
  }
  return walk;
}

/* the walks its character's moves name that are built, not borrowed (tawna's), each from its pose, once it faces
   the way crash does */
static void BuildWalks(stand_in *s) {
  char names[STANDIN_CHARACTER_ANIMS_MAX][STANDIN_NAME_LENGTH+1];
  const char *pose_spec;
  svtx_frame *pose;
  entry *walk;
  int i, count;

  count = StandInCharacterAnims(NSEIDToString(s->model->eid), names);
  for (i=0;i<count && s->anim_count<STANDIN_ANIMS_MAX;i++) {
    if (!(pose_spec = StandInBuiltWalkPose(names[i])) || !(pose = FrameOf(s, pose_spec))) { continue; }
    if ((walk = BuiltWalk(s, NSStringToEID(names[i]), pose)))
      s->anims[s->anim_count++] = walk;
  }
}

/* each animation drawn with its model, its frames finding the linked model as the chosen one's do */
static void ReadAnims(stand_in *s, uint8_t *pages, size_t size) {
  eid_t names[STANDIN_ANIMS_MAX];
  entry *anim;
  int i, j, count;

  count = StandInModelAnims(pages, size, s->model->eid, names, STANDIN_ANIMS_MAX);
  for (i=0;i<count;i++) {
    if (!(anim = BorrowEntry(pages, size, names[i]))) { continue; }
    BorrowItemsToPointers(anim);
    for (j=0;j<anim->item_count;j++)
      ((svtx_frame*)anim->items[j])->tgeo = (eid_t)&s->pte;
    s->anims[s->anim_count++] = anim;
  }
}

SDL_COMPILE_TIME_ASSERT(turned_frame_fits, STANDIN_FRAME_WORDS >= RIDE_FRAME_WORDS); /* RideTurn fills it */
static uint32_t turned_words[STANDIN_FRAME_WORDS];

static void TurnFrames(entry *anim, uint32_t turn) {
  svtx_frame *frame, *turned;
  int i, coloured, fits;

  coloured = anim->type == STANDIN_COLOURED_ANIM_TYPE;
  turned = (svtx_frame*)turned_words;
  for (i=0;i<anim->item_count;i++) {
    frame = (svtx_frame*)anim->items[i];
    fits = coloured ? RideTurnPlaces(frame, turn, turned) : RideTurn(frame, turn, turned);
    if (fits)
      memcpy(frame, turned, sizeof(svtx_frame) + frame->length*sizeof(svtx_vertex));
  }
}

/* facing the way crash does: every frame of its animations turned about its middle, once */
static void Turn(stand_in *s) {
  uint32_t turn;
  int i;

  turn = StandInModelTurn(NSEIDToString(s->model->eid));
  if (!turn) { return; }
  TurnFrames(s->anim, turn);
  for (i=0;i<s->anim_count;i++)
    TurnFrames(s->anims[i], turn);
}

/* the first frame its idle shows, for a character with one; else its chosen animation's first */
static svtx_frame *StandingPose(stand_in *s) {
  char model[STANDIN_NAME_LENGTH+1];
  const char *idle;
  svtx_frame *pose;

  SDL_strlcpy(model, NSEIDToString(s->model->eid), sizeof(model));
  idle = StandInCharacterAnim(model, STANDIN_MOVE_IDLE, 0);
  pose = idle ? FrameOf(s, idle) : 0;
  return pose ? pose : FirstFrame(s->anim);
}

typedef int32_t (*frame_height_fn)(const svtx_frame *frame, const svtx_frame *standing);

static void SetFrameHeights(entry *anim, const svtx_frame *standing, frame_height_fn height) {
  svtx_frame *frame;
  int i;

  for (i=0;i<anim->item_count;i++) {
    frame = (svtx_frame*)anim->items[i];
    if (frame != standing) { frame->y = height(frame, standing); }
  }
}

static void ShiftFrames(entry *anim, int32_t up) {
  int i;

  for (i=0;i<anim->item_count;i++)
    ((svtx_frame*)anim->items[i])->y += up;
}

static void ShiftFramesAcross(entry *anim, int32_t dx, int32_t dz) {
  int i;

  for (i=0;i<anim->item_count;i++) {
    ((svtx_frame*)anim->items[i])->x += dx;
    ((svtx_frame*)anim->items[i])->z += dz;
  }
}

/* a listed model moved across to put its standing pose's middle over crash */
static void Centre(stand_in *s) {
  int32_t dx, dz;
  int i;

  if (!StandInCentreShift(NSEIDToString(s->model->eid), StandingPose(s), &dx, &dz)) { return; }
  ShiftFramesAcross(s->anim, dx, dz);
  for (i=0;i<s->anim_count;i++)
    ShiftFramesAcross(s->anims[i], dx, dz);
}

static int32_t ModelScale(stand_in *s) {
  tgeo_header *header;

  header = (tgeo_header*)((uint8_t*)s->model + s->model->item_offsets[0]);
  return header->scale_y * StandInModelSize(NSEIDToString(s->model->eid)) / 100;
}

/* a spinning model, every frame moved to turn about its standing pose's middle, lifted back above the floor when it's
   drawn: stood on the floor, it turned about crash's feet and swung round them */
static void SpinAboutMiddle(stand_in *s) {
  svtx_frame *pose;
  int32_t scale, middle, lowest;
  int i, v;

  scale = ModelScale(s);
  pose = StandingPose(s);
  middle = StandInMiddleY(pose);
  for (lowest=INT32_MAX, v=0;v<(int)pose->length;v++)
    lowest = SDL_min(lowest, pose->y - 128 + pose->vertices[v].y);
  s->lift = StandInSpinLiftY(middle - lowest, scale);
  ShiftFrames(s->anim, -middle);
  for (i=0;i<s->anim_count;i++)
    ShiftFrames(s->anims[i], -middle);
}

/* how a flagged model's frames are each brought to the floor; 0 for one that keeps its own rise and fall */
static frame_height_fn FrameHeight(const char *model) {
  if (StandInLeapsLow(model)) { return StandInLowLeapY; }
  return StandInKeptAboveFloor(model) ? StandInAboveFloorY : 0;
}

/* every frame moved up or down the same, by its standing pose: each frame's lowest point can be a swinging arm (koala
   kong's run) */
static void SetOnFloor(stand_in *s) {
  frame_height_fn height;
  svtx_frame *pose;
  int32_t scale, up;
  int i;

  scale = ModelScale(s);
  pose = StandingPose(s);
  up = StandInFloorY(pose, scale) - pose->y + StandInFloatY(NSEIDToString(s->model->eid), scale);
  ShiftFrames(s->anim, up);
  for (i=0;i<s->anim_count;i++)
    ShiftFrames(s->anims[i], up);
  if (!(height = FrameHeight(NSEIDToString(s->model->eid)))) { return; }
  SetFrameHeights(s->anim, pose, height);
  for (i=0;i<s->anim_count;i++)
    SetFrameHeights(s->anims[i], pose, height);
}

/* a crash 2 or 3 model's level, from its disc's files the launcher extracted, converted to crash 1's formats */
static uint8_t *SequelPages(const player_model *model, size_t *size) {
  char nsf[64];
  uint8_t *pages;

  StandInSequelLevelPath(model, nsf, sizeof(nsf));
  pages = SequelReadConverted(nsf, model->game, NSStringToEID(model->anim), size);
  if (!pages)
    fprintf(stderr, "%s is missing or can't be converted, so Crash is drawn\n", nsf);
  return pages;
}

static entry *Anim(stand_in *s, eid_t name) {
  int i;

  for (i=0;i<s->anim_count;i++) {
    if (s->anims[i]->eid == name) { return s->anims[i]; }
  }
  return 0;
}

/* the character's run of animations for what crash is doing, with the frames each plays; 0 long for a model with no
   table, or one missing an animation */
static void MoveRun(stand_in *s, int move, entry *anims[STANDIN_RUN_MAX], standin_run *run) {
  char model[STANDIN_NAME_LENGTH+1], name[STANDIN_NAME_LENGTH+1];
  const char *anim;
  int i;

  SDL_strlcpy(model, NSEIDToString(s->model->eid), sizeof(model));
  run->length = 0;
  for (i=0;i<STANDIN_RUN_MAX && (anim = StandInCharacterAnim(model, move, i));i++) {
    StandInAnimName(anim, name);
    if (!(anims[i] = Anim(s, NSStringToEID(name)))) { return; }
    run->counts[i] = StandInAnimFrames(anim, anims[i]->item_count, &run->firsts[i], &run->steps[i]);
  }
  run->length = i;
}

/* the average lowest point of its idle, which it plays as it rides, above the floor in world units */
static int32_t RestY(stand_in *s) {
  static const svtx_frame *poses[REST_POSES_MAX];
  entry *anims[STANDIN_RUN_MAX];
  standin_run run;
  int i, j, count;

  MoveRun(s, STANDIN_MOVE_IDLE, anims, &run);
  for (i=0, count=0;i<run.length;i++) {
    for (j=0;j<run.counts[i] && count<REST_POSES_MAX;j++)
      poses[count++] = (svtx_frame*)anims[i]->items[run.firsts[i] + j*run.steps[i]];
  }
  if (!count) { poses[count++] = FirstFrame(s->anim); }
  return StandInRestY(poses, count, ModelScale(s)) + s->lift;
}

static void Read(stand_in *s, const player_model *model) {
  uint8_t *pages;
  size_t size;

  pages = StandInIsSequel(model) ? SequelPages(model, &size) : BorrowLevelPages(model->lid, &size);
  if (!pages) { return; }
  if (StandInIsSprite(model)) {
    ReadSprite(s, model, pages, size);
    free(pages);
    return;
  }
  s->anim = BorrowEntry(pages, size, NSStringToEID(model->anim));
  if (s->anim && !StandInIsAnim(s->anim)) {
    free(s->anim);
    s->anim = 0;
  }
  if (s->anim) {
    BorrowItemsToPointers(s->anim);
    s->model = BorrowEntry(pages, size, FirstFrame(s->anim)->tgeo);
  }
  if (s->model) {
    ReadPages(s, pages, size);
    ReadAnims(s, pages, size);
    ReadCharacterAnims(s, pages, size);
  }
  free(pages);
  if (s->model) {
    Close(s);
    Turn(s);
    BuildWalks(s);
    Centre(s);
    if (StandInSpins(NSEIDToString(s->model->eid)))
      SpinAboutMiddle(s);
    else
      SetOnFloor(s);
    s->top = StandInTopY(StandInHeightY(StandingPose(s), ModelScale(s)),
      StandInFloatHeightY(NSEIDToString(s->model->eid)), s->lift);
    s->rest = RestY(s);
  }
}

static int IsExtracted(const player_model *model) {
  char nsf[64];
  FILE *file;

  StandInSequelLevelPath(model, nsf, sizeof(nsf));
  if (!(file = fopen(nsf, "rb"))) { return 0; }
  fclose(file);
  return 1;
}

/* crash's ghost and his slide are only crash 2's for a player who has it: without it, there's nothing to read or
   complain of */
static int IsReadable(int idx, const player_model *model) {
  return !StandInIsCrash(model) && (idx < SETTINGS_PLAYER_COUNT || IsExtracted(model));
}

/* borrowed once for each model it's given */
static stand_in *BorrowedAs(int idx, const player_model *model) {
  stand_in *s;

  s = &stand_ins[idx];
  if (s->tried && StandInModelsEqual(&s->read_for, model)) { return s; }
  Forget(s);
  s->tried = 1;
  s->read_for = *model;
  if (IsReadable(idx, model))
    Read(s, model);
  return s;
}

/* a page a player's model has borrowed: never the level's own, which a zone can leave unloaded or unload */
static nsd_pte *Probe(eid_t tpage) {
  int idx;

  idx = BorrowedSlotOf(texture_pages, NS_TEXTURE_PAGE_COUNT, tpage);
  return idx < 0 ? 0 : texture_pages[idx].pte;
}

static int BorrowPage(stand_in *s, eid_t name) {
  int i;

  for (i=0;i<s->page_count;i++) {
    if (s->pages[i]->eid != name) { continue; }
    return BorrowTextureSlot(texture_pages, NS_TEXTURE_PAGE_COUNT, s->pages[i], &s->page_ptes[i]) >= 0;
  }
  return 0;
}

/* into free slots; 0 if any can't be: no copy of it, or no slot free */
static int BorrowMissingPages(stand_in *s, tgeo_header *header) {
  eid_t missing[STANDIN_PAGES_MAX];
  int i, count;

  count = StandInMissingPages(header, Probe, missing);
  if (count < 0) { return 0; }
  for (i=0;i<count;i++) {
    if (!BorrowPage(s, missing[i])) { return 0; }
  }
  return 1;
}

/* at the character's size (its chosen model's): its copy's scale, which the floor it stands on is worked out by too */
static void Resize(tgeo_header *header, eid_t model) {
  int percent;

  percent = StandInModelSize(NSEIDToString(model));
  header->scale_x = header->scale_x * percent / 100;
  header->scale_y = header->scale_y * percent / 100;
  header->scale_z = header->scale_z * percent / 100;
}

/* a copy of model linked to this level's texture pages; 0 if it can't be */
static entry *Linked(stand_in *s, entry *model) {
  entry *linked;

  linked = BorrowCopyEntry(model);
  if (!linked) { return 0; }
  BorrowItemsToPointers(linked);
  if (!BorrowMissingPages(s, (tgeo_header*)linked->items[0])
    || !StandInLinkTextures((tgeo_header*)linked->items[0], Probe)) {
    free(linked);
    return 0;
  }
  StandInDrawBothSides((tgeo_header*)linked->items[0]);
  Resize((tgeo_header*)linked->items[0], s->model->eid);
  return linked;
}

static void FindBy(nsd_pte *pte, entry *linked) {
  pte->entry_ptr = linked;
  pte->eid = linked->eid;
}

static void ForgetLinks(stand_in *s) {
  int i;

  free(s->linked);
  s->linked = 0;
  for (i=0;i<s->other_count;i++) {
    free(s->others[i].linked);
    s->others[i].linked = 0;
  }
}

/* every model it's drawn with: if any can't be, none is, as an animation of it would find nothing to draw */
static int LinkAll(stand_in *s) {
  int i;

  if (!(s->linked = Linked(s, s->model))) { return 0; }
  FindBy(&s->pte, s->linked);
  FirstFrame(s->anim)->tgeo = (eid_t)&s->pte;
  for (i=0;i<s->other_count;i++) {
    if (!(s->others[i].linked = Linked(s, s->others[i].model))) { return 0; }
    FindBy(&s->others[i].pte, s->others[i].linked);
  }
  return 1;
}

/* one that can't be gives back the slots it took, for the level's own pages */
static void Link(stand_in *s) {
  if (LinkAll(s)) { return; }
  ForgetLinks(s);
  GiveBackSlots(s);
}

/* a level loaded (dying reloads it too) has page tables of its own, so links into the old ones are stale */
void StandInForgetLevel(void) {
  int i;

  for (i=0;i<STANDIN_COUNT;i++) {
    ForgetLinks(&stand_ins[i]);
    stand_ins[i].link_tried = 0;
    stand_ins[i].sprite_ready = 0;
    memset(&stand_ins[i].clock, 0, sizeof(stand_ins[i].clock));
  }
}

/* the title's screens each load their own pages: slots borrowed on one would crowd out the next one's */
void StandInForgetScreen(void) {
  int i;

  StandInForgetLevel();
  for (i=0;i<STANDIN_COUNT;i++)
    GiveBackSlots(&stand_ins[i]);
}

/* its texture page, the level's own or borrowed into it */
static int SpriteReady(stand_in *s) {
  if (!s->sprite_ready)
    s->sprite_ready = Probe(s->sprite->tpage) || BorrowPage(s, s->sprite->tpage);
  return s->sprite_ready;
}

/* 0 if it can't be drawn in this level */
static stand_in *ReadyAs(int idx, const player_model *model) {
  stand_in *s;

  s = BorrowedAs(idx, model);
  if (s->sprite) { return SpriteReady(s) ? s : 0; }
  if (!s->anim || !s->model) { return 0; }
  if (!s->link_tried) {
    s->link_tried = 1;
    Link(s);
  }
  return s->linked ? s : 0;
}

static stand_in *Ready(int player_idx) {
  return ReadyAs(player_idx, &game_settings.models[player_idx]);
}

/* what a player waiting to respawn is drawn as; 0 if that's just as he is when he plays, or it can't be drawn */
static stand_in *CrashGhost(int player_idx) {
  const player_model *own;
  player_model ghost;

  if (!CoopRespawnWaits(&respawns, player_idx)) { return 0; }
  own = &game_settings.models[player_idx];
  ghost = StandInGhostModel(own);
  if (StandInModelsEqual(&ghost, own)) { return 0; }
  return ReadyAs(CRASH_GHOST, &ghost);
}

static int MoveFrames(stand_in *s, int move) {
  entry *anims[STANDIN_RUN_MAX];
  standin_run run;

  MoveRun(s, move, anims, &run);
  return StandInRunFrames(&run);
}

/* the frame of a move that starts afresh; in the air, move is made the jump or the fall */
static int FreshFrame(stand_in *s, const char *model, int *move) {
  int fall_frames, pace;

  pace = StandInModelPace(model);
  if (*move == STANDIN_MOVE_SPIN) { return StandInSpinFrame(s->clock.frames, MoveFrames(s, *move), pace); }
  if (*move == STANDIN_MOVE_DEATH || *move == STANDIN_MOVE_SLIDE) {
    return StandInOnceFrame(s->clock.frames, MoveFrames(s, *move), pace);
  }
  fall_frames = StandInHasOwnFall(model) ? MoveFrames(s, STANDIN_MOVE_FALL) : 0;
  return StandInAirFrame(&s->clock, MoveFrames(s, STANDIN_MOVE_JUMP), fall_frames, pace, move);
}

/* the move it's shown doing, its clock moved on: once a game frame, however often it's asked */
static int TickMove(stand_in *s, int move, entry *crash_anim, const gool_object *obj) {
  char model[STANDIN_NAME_LENGTH+1];

  SDL_strlcpy(model, NSEIDToString(s->sprite ? s->code->eid : s->model->eid), sizeof(model));
  move = StandInShownMove(model, move, NSEIDToString(crash_anim->eid), obj->status_a & CRASH_ON_FLOOR);
  StandInClockTick(&s->clock, move, obj->velocity.y > 0, frames_elapsed, paused);
  return move;
}

/* the animation shown and its frame: the character's for move, or else its standing pose */
static entry *ShownAnim(stand_in *s, int move, svtx_frame **frame) {
  entry *anims[STANDIN_RUN_MAX];
  standin_run run;
  char model[STANDIN_NAME_LENGTH+1];
  int at, item, step;

  SDL_strlcpy(model, NSEIDToString(s->model->eid), sizeof(model));
  MoveRun(s, move, anims, &run);
  if (!run.length) {
    *frame = StandingPose(s);
    return s->anim;
  }
  if (StandInStartsAfresh(model, move)) {
    at = FreshFrame(s, model, &move);
    MoveRun(s, move, anims, &run);
    item = StandInRunItem(&run, at, &step);
  } else
    item = StandInLoopedItem(&run, s->clock.now / StandInModelPace(model), &step);
  *frame = (svtx_frame*)anims[step]->items[item];
  return anims[step];
}

/* a sprite is flat, so it faces the camera rather than the way crash does, or it'd be edge on in a side-scroll level */
static void DrawSprite(stand_in *s, int move, void *ot, gool_object *obj) {
  int32_t up;
  ang rot;

  up = StandInAtScale(StandInFloatHeightY(NSEIDToString(s->code->eid)), obj->scale.y);
  rot = obj->rot;
  obj->rot.y = obj->rot.z = 0; /* on the hog, rot.z is the way he's going, not a roll */
  obj->rot.x = StandInSpriteTurn(move, s->clock.frames);
  obj->trans.y += up;
  GoolSpriteTransform(obj, s->sprite, s->clock.now % s->sprite->length, ot);
  obj->trans.y -= up;
  obj->rot = rot;
}

/* how far its frames are raised as they're drawn, in world units */
static int32_t RaisedY(stand_in *s) {
  int32_t part;
  uint32_t at;

  at = DrawnFrame(&part);
  return StandInBobY(NSEIDToString(s->model->eid), at, part) + s->lift;
}

static void DrawShown(stand_in *s, int move, void *ot, gool_object *obj) {
  svtx_frame *frame;
  entry *anim;
  standin_spin spin;
  int32_t up, part;
  uint32_t at;

  if (s->sprite) {
    DrawSprite(s, move, ot, obj);
    return;
  }
  anim = ShownAnim(s, move, &frame);
  at = DrawnFrame(&part);
  up = StandInAtScale(RaisedY(s), obj->scale.y);
  spin = StandInSpin(NSEIDToString(s->model->eid), at, part);
  obj->trans.y += up;
  obj->rot.x += spin.round;
  obj->rot.y += spin.over;
  obj->rot.z += spin.roll;
  if (anim->type == STANDIN_COLOURED_ANIM_TYPE)
    GfxTransformCvtxInOutfit((cvtx_frame*)frame, ot, obj, s == &stand_ins[CRASH_SLIDE] ? CoopPlayerOutfit(obj) : 0);
  else
    GfxTransformSvtxInOutfit(frame, ot, obj, 0);
  obj->rot.z -= spin.roll;
  obj->rot.y -= spin.over;
  obj->rot.x -= spin.round;
  obj->trans.y -= up;
}

/* how far player_idx's model is lifted to put its top at crash's head; 0 for crash, or a sprite */
int32_t StandInLiftToHeadY(int player_idx) {
  stand_in *s;

  if (player_idx == COOP_NOT_A_PLAYER) { return 0; }
  s = Ready(player_idx);
  if (!s || s->sprite) { return 0; }
  return StandInHeadHeightLiftY(s->top);
}

/* crash is drawn when a player's model can't be read */
int StandInTakesPlaceOf(int player_idx) {
  return Ready(player_idx) != 0;
}

/* the model obj is shown as, if it's drawn as one; 0 for crash, or a sprite */
static stand_in *ShownModel(gool_object *obj) {
  stand_in *s;
  int player_idx;

  player_idx = CoopShownPlayer(obj);
  if (player_idx == COOP_NOT_A_PLAYER) { return 0; }
  s = Ready(player_idx);
  if (!s || s->sprite) { return 0; }
  return s;
}

/* the top of player_idx's model above the floor, in world units: crash's height for crash, and near it for a sprite */
int32_t StandInPlayerTopY(int player_idx) {
  stand_in *s = Ready(player_idx);

  if (!s || s->sprite) { return STANDIN_CRASH_HEIGHT_Y; }
  return s->top;
}

/* where a rider sits on player_idx's model, above the floor in world units: a character's as it runs can be far from
   its standing height */
int32_t StandInCarrierSeatY(int player_idx, entry *crash_anim, const gool_object *obj) {
  stand_in *s = Ready(player_idx);
  svtx_frame *frame;
  int move;

  if (!s || s->sprite) { return StandInPlayerTopY(player_idx); }
  move = StandInCrashMove(NSEIDToString(crash_anim->eid));
  ShownAnim(s, TickMove(s, move, crash_anim, obj), &frame);
  return StandInSeatY(frame, ModelScale(s)) + RaisedY(s);
}

/* the bottom of player_idx's model as something else carries it, above its own floor in world units; 0 for crash */
int32_t StandInRiderBottomY(int player_idx) {
  stand_in *s = Ready(player_idx);

  if (!s) { return 0; }
  if (s->sprite) { return StandInSpriteFloatY(NSEIDToString(s->code->eid)); }
  return s->rest;
}

/* the top of the model obj is shown as, above the floor in world units: crash's height, when he's crash */
int32_t StandInShownTopY(gool_object *obj) {
  stand_in *s = ShownModel(obj);

  if (!s) { return STANDIN_CRASH_HEIGHT_Y; }
  return s->top;
}

/* the middle of the model obj is shown as, above the floor in world units */
int32_t StandInShownMiddleY(gool_object *obj) {
  stand_in *s = ShownModel(obj);

  if (!s) { return STANDIN_CRASH_HEIGHT_Y / 2; }
  return StandInModelMiddleY(s->top, StandInFloatHeightY(NSEIDToString(s->model->eid)), s->lift);
}

static void DrawUnflipped(stand_in *s, int move, void *ot, gool_object *obj) {
  int32_t scale_x;

  scale_x = obj->scale.x;
  obj->scale.x = abs(scale_x); /* the game flips crash for some moves, for his animations, not another model's */
  DrawShown(s, move, ot, obj);
  obj->scale.x = scale_x;
}

static void DrawAs(int player_idx, int move, entry *crash_anim, void *ot, gool_object *obj) {
  stand_in *s = Ready(player_idx);

  DrawUnflipped(s, TickMove(s, move, crash_anim, obj), ot, obj);
}

/* it only flaps: crash's own animation is the one he died in */
static void DrawCrashGhost(stand_in *s, void *ot, gool_object *obj) {
  StandInClockTick(&s->clock, STANDIN_MOVE_IDLE, 0, frames_elapsed, paused);
  DrawUnflipped(s, STANDIN_MOVE_IDLE, ot, obj);
}

/* two crashes share the slide's model, so its clock is set to the one sliding's. his spin's state, which a slide is
   played as, turns him round and round, so he's faced the way he goes. 0 if it can't be drawn */
static int DrawSlide(int player_idx, entry *crash_anim, void *ot, gool_object *obj) {
  const player_model *own = &game_settings.models[player_idx];
  player_model model = StandInSlideModel(own);
  stand_in *s = ReadyAs(StandInIsCrash(own) ? CRASH_SLIDE : player_idx, &model);
  int32_t spun;
  int move;

  if (!s) { return 0; }
  move = TickMove(s, STANDIN_MOVE_SLIDE, crash_anim, obj);
  s->clock.frames = SlideFrame(obj);
  spun = obj->rot.x;
  obj->rot.x = obj->target_rot.x;
  DrawUnflipped(s, move, ot, obj);
  obj->rot.x = spun;
  return 1;
}

/* only for a player whose model takes his place (StandInTakesPlaceOf) */
void StandInDrawAs(int player_idx, entry *crash_anim, void *ot, gool_object *obj) {
  DrawAs(player_idx, StandInCrashMove(NSEIDToString(crash_anim->eid)), crash_anim, ot, obj);
}

void StandInDrawRiding(int player_idx, entry *crash_anim, void *ot, gool_object *obj) {
  DrawAs(player_idx, StandInRiderMove(NSEIDToString(crash_anim->eid)), crash_anim, ot, obj);
}

/* the player drawn as his model, or his ghost's, where crash would be, doing what crash is if it can; 0 if crash's
   own should be drawn */
int StandInDraw(entry *crash_anim, void *ot, gool_object *obj) {
  stand_in *ghost;
  int player_idx;

  player_idx = CoopShownPlayer(obj);
  if (player_idx == COOP_NOT_A_PLAYER) { return 0; }
  if ((ghost = CrashGhost(player_idx))) {
    DrawCrashGhost(ghost, ot, obj);
    return 1;
  }
  if (SlideIsOn(obj) && DrawSlide(player_idx, crash_anim, ot, obj)) { return 1; }
  if (!StandInTakesPlaceOf(player_idx)) { return 0; }
  StandInDrawAs(player_idx, crash_anim, ot, obj);
  return 1;
}
