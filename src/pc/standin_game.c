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
#include "gfx.h"
#include "settings.h"
#include "formats/svtx.h"

extern ns_struct ns;
extern int frames_elapsed;
extern page_struct texture_pages[NS_TEXTURE_PAGE_COUNT];

/* a model of the character's other than the one chosen, whose animations its moves name (papu papu's are spread over three) */
typedef struct {
  entry *model;          /* as read: its texture pages still named, its items still offsets */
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
} stand_in;

static stand_in stand_ins[SETTINGS_PLAYER_COUNT];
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
    if (slot->page == (page*)s->pages[i]) { return 1; }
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

/* it's seen from every side, as the player turns */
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
  if (!found || s->page_count == STANDIN_PAGES_MAX || !(s->pages[s->page_count] = (tpage*)malloc(PAGE_SIZE))) { return; }
  memcpy(s->pages[s->page_count++], found, PAGE_SIZE);
}

#define CODE_ANIMS_ITEM 5 /* an object's code entry's animations */

static void ReadSprite(stand_in *s, const player_model *model, uint8_t *pages, size_t size) {
  entry *code;

  code = BorrowEntry(pages, size, NSStringToEID((char*)model->anim));
  if (!code) { return; }
  s->code = code;
  BorrowItemsToPointers(code);
  if (code->item_count <= CODE_ANIMS_ITEM) { return; }
  s->sprite = StandInSpriteAnim(code->items[CODE_ANIMS_ITEM],
    code->item_offsets[CODE_ANIMS_ITEM+1] - code->item_offsets[CODE_ANIMS_ITEM], model->sprite);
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

static uint32_t retargeted_words[RIDE_FRAME_WORDS];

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

/* the animations its character's moves name that aren't drawn with its model: retargeted onto it, else from its other models */
static void ReadCharacterAnims(stand_in *s, uint8_t *pages, size_t size) {
  char names[STANDIN_CHARACTER_ANIMS_MAX][STANDIN_NAME_LENGTH+1];
  entry *anim;
  nsd_pte *pte;
  int i, count;

  count = StandInCharacterAnims(NSEIDToString(s->model->eid), names);
  for (i=0;i<count && s->anim_count<STANDIN_ANIMS_MAX;i++) {
    if (HasAnim(s, NSStringToEID(names[i])) || !(anim = BorrowEntry(pages, size, NSStringToEID(names[i])))) { continue; }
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
  if (!(walk = malloc(head + STANDIN_WALK_STEPS*frame_size))) { return 0; }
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

static uint32_t turned_words[RIDE_FRAME_WORDS];

static void TurnFrames(entry *anim, uint32_t turn) {
  svtx_frame *frame, *turned;
  int i;

  turned = (svtx_frame*)turned_words;
  for (i=0;i<anim->item_count;i++) {
    frame = (svtx_frame*)anim->items[i];
    if (RideTurn(frame, turn, turned))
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

static void LiftFrames(entry *anim, const svtx_frame *standing) {
  svtx_frame *frame;
  int i;

  for (i=0;i<anim->item_count;i++) {
    frame = (svtx_frame*)anim->items[i];
    if (frame != standing) { frame->y = StandInAboveFloorY(frame, standing); }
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

/*
 * on the floor where crash, standing, would be, by its standing pose (StandingPose): every frame
 * of its animations moved up or down the same, so each keeps its own rise and fall. not each
 * frame's lowest point, which can be a swinging arm (koala kong's run)
 */
/* a spinning model, every frame moved to turn about its standing pose's middle, lifted back above the floor when it's
   drawn: stood on the floor, it turned about crash's feet and swung round them */
static void SpinAboutMiddle(stand_in *s) {
  tgeo_header *header;
  svtx_frame *pose;
  int32_t scale, middle, lowest;
  int i, v;

  header = (tgeo_header*)((uint8_t*)s->model + s->model->item_offsets[0]);
  scale = header->scale_y * StandInModelSize(NSEIDToString(s->model->eid)) / 100;
  pose = StandingPose(s);
  middle = StandInMiddleY(pose);
  for (lowest=INT32_MAX, v=0;v<(int)pose->length;v++)
    lowest = SDL_min(lowest, pose->y - 128 + pose->vertices[v].y);
  s->lift = StandInSpinLiftY(middle - lowest, scale);
  ShiftFrames(s->anim, -middle);
  for (i=0;i<s->anim_count;i++)
    ShiftFrames(s->anims[i], -middle);
}

static void SetOnFloor(stand_in *s) {
  tgeo_header *header;
  svtx_frame *pose;
  int32_t scale, up;
  int i;

  header = (tgeo_header*)((uint8_t*)s->model + s->model->item_offsets[0]);
  scale = header->scale_y * StandInModelSize(NSEIDToString(s->model->eid)) / 100;
  pose = StandingPose(s);
  up = StandInFloorY(pose, scale) - pose->y + StandInFloatY(NSEIDToString(s->model->eid), scale);
  ShiftFrames(s->anim, up);
  for (i=0;i<s->anim_count;i++)
    ShiftFrames(s->anims[i], up);
  if (!StandInKeptAboveFloor(NSEIDToString(s->model->eid))) { return; }
  LiftFrames(s->anim, pose);
  for (i=0;i<s->anim_count;i++)
    LiftFrames(s->anims[i], pose);
}

static void Read(stand_in *s, const player_model *model) {
  uint8_t *pages;
  size_t size;

  pages = BorrowLevelPages(model->lid, &size);
  if (!pages) { return; }
  if (StandInIsSprite(model)) {
    ReadSprite(s, model, pages, size);
    free(pages);
    return;
  }
  s->anim = BorrowEntry(pages, size, NSStringToEID((char*)model->anim));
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
  }
}

/* the player's model, borrowed once for each setting it's given */
static stand_in *Borrowed(int player_idx) {
  stand_in *s;
  const player_model *model;

  s = &stand_ins[player_idx];
  model = &game_settings.models[player_idx];
  if (s->tried && StandInModelsEqual(&s->read_for, model)) { return s; }
  Forget(s);
  s->tried = 1;
  s->read_for = *model;
  if (!StandInIsCrash(model))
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

/* a copy of model linked to this level's texture pages, drawn from both sides, at the character's size; 0 if it can't be */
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
  pte->entry = linked;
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

  for (i=0;i<SETTINGS_PLAYER_COUNT;i++) {
    ForgetLinks(&stand_ins[i]);
    stand_ins[i].link_tried = 0;
    stand_ins[i].sprite_ready = 0;
  }
}

/* its texture page, the level's own or borrowed into it */
static int SpriteReady(stand_in *s) {
  if (!s->sprite_ready)
    s->sprite_ready = Probe(s->sprite->tpage) || BorrowPage(s, s->sprite->tpage);
  return s->sprite_ready;
}

static stand_in *Ready(int player_idx) {
  stand_in *s;

  s = Borrowed(player_idx);
  if (s->sprite) { return SpriteReady(s) ? s : 0; }
  if (!s->anim || !s->model) { return 0; }
  if (!s->link_tried) {
    s->link_tried = 1;
    Link(s);
  }
  return s->linked ? s : 0;
}

static entry *Anim(stand_in *s, eid_t name) {
  int i;

  for (i=0;i<s->anim_count;i++) {
    if (s->anims[i]->eid == name) { return s->anims[i]; }
  }
  return 0;
}

/* the character's run of animations for what crash is doing, with the frames each plays; 0 long for a model with no table */
static int MoveRun(stand_in *s, int move, entry *run[STANDIN_RUN_MAX], int firsts[STANDIN_RUN_MAX],
  int steps[STANDIN_RUN_MAX], int counts[STANDIN_RUN_MAX]) {
  char model[STANDIN_NAME_LENGTH+1], name[STANDIN_NAME_LENGTH+1];
  const char *anim;
  int length;

  SDL_strlcpy(model, NSEIDToString(s->model->eid), sizeof(model));
  for (length=0;length<STANDIN_RUN_MAX && (anim = StandInCharacterAnim(model, move, length));length++) {
    StandInAnimName(anim, name);
    if (!(run[length] = Anim(s, NSStringToEID(name)))) { return 0; }
    counts[length] = StandInAnimFrames(anim, run[length]->item_count, &firsts[length], &steps[length]);
  }
  return length;
}

/*
 * the animation shown and its frame: the character's for crash's move (StandInMoveFrame), or
 * else the chosen one's first frame
 */
static entry *ShownAnim(stand_in *s, entry *crash_anim, int crash_frame, svtx_frame **frame) {
  entry *run[STANDIN_RUN_MAX];
  int firsts[STANDIN_RUN_MAX], steps[STANDIN_RUN_MAX], counts[STANDIN_RUN_MAX];
  char model[STANDIN_NAME_LENGTH+1];
  int move, length, at, step;

  move = StandInCrashMove(NSEIDToString(crash_anim->eid));
  if ((length = MoveRun(s, move, run, firsts, steps, counts))) {
    SDL_strlcpy(model, NSEIDToString(s->model->eid), sizeof(model));
    at = StandInMoveFrame(StandInTimedMove(model, move), crash_frame, crash_anim->item_count, counts, length,
      frames_elapsed / StandInModelPace(model), &step);
    *frame = (svtx_frame*)run[step]->items[firsts[step] + steps[step]*at];
    return run[step];
  }
  *frame = FirstFrame(s->anim);
  return s->anim;
}

static void DrawShown(stand_in *s, entry *crash_anim, int crash_frame, void *ot, gool_object *obj) {
  svtx_frame *frame;
  entry *anim;
  standin_spin spin;
  int32_t up, part;
  uint32_t at;

  if (s->sprite) {
    up = StandInSpriteFloatY(NSEIDToString(s->code->eid));
    obj->trans.y += up;
    GoolSpriteTransform(obj, s->sprite, frames_elapsed % s->sprite->length, ot);
    obj->trans.y -= up;
    return;
  }
  anim = ShownAnim(s, crash_anim, crash_frame, &frame);
  at = DrawnFrame(&part);
  up = StandInBobY(NSEIDToString(s->model->eid), at, part) + s->lift;
  spin = StandInSpin(NSEIDToString(s->model->eid), at, part);
  obj->trans.y += up;
  obj->rot.x += spin.round; /* its heading */
  obj->rot.y += spin.over;  /* its pitch */
  obj->rot.z += spin.roll;  /* its roll */
  if (anim->type == STANDIN_COLOURED_ANIM_TYPE)
    GfxTransformCvtx((cvtx_frame*)frame, ot, obj);
  else
    GfxTransformSvtxInOutfit(frame, ot, obj, 0);
  obj->rot.z -= spin.roll;
  obj->rot.y -= spin.over;
  obj->rot.x -= spin.round;
  obj->trans.y -= up;
}

/* the player drawn as his model, standing where crash would, doing what crash is if it can; 0 if he's crash, or it can't be drawn here */
int StandInDraw(entry *crash_anim, int crash_frame, void *ot, gool_object *obj) {
  stand_in *s;
  int32_t scale_x;
  int player_idx;

  player_idx = CoopPlayerIndex(obj);
  if (player_idx == COOP_NOT_A_PLAYER || !CoopLevelShowsOutfits(ns.ldat->lid)) { return 0; }
  if (!StandInLevelShowsModels(ns.ldat->lid)) { return 0; }
  s = Ready(player_idx);
  if (!s) { return 0; }
  scale_x = obj->scale.x;
  obj->scale.x = abs(scale_x); /* the game flips crash for some moves (a negative scale), for his animations, not another model's */
  DrawShown(s, crash_anim, crash_frame, ot, obj);
  obj->scale.x = scale_x;
  return 1;
}
