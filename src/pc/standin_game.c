/*
 * stand-ins in the game: borrowing a player's model and drawing it. see standin.h
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <SDL2/SDL.h>
#include "standin.h"
#include "borrow.h"
#include "coop.h"
#include "gfx.h"
#include "settings.h"
#include "formats/svtx.h"

extern ns_struct ns;
extern int frames_elapsed;
extern page_struct texture_pages[NS_TEXTURE_PAGE_COUNT];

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
  entry *browse[STANDIN_BROWSE_MAX]; /* every animation drawn with its model in its level */
  int browse_count;
  int browsing;          /* the one shown, or STANDIN_NOT_BROWSING for its first frame */
} stand_in;

static stand_in stand_ins[SETTINGS_PLAYER_COUNT];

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
  for (i=0;i<s->browse_count;i++)
    free(s->browse[i]);
  free(s->code);
  free(s->anim);
  free(s->model);
  free(s->linked);
  memset(s, 0, sizeof(*s));
  s->browsing = STANDIN_NOT_BROWSING;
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

/* copies of every texture page it names, for a level that hasn't them */
static void ReadPages(stand_in *s, uint8_t *pages, size_t size) {
  eid_t names[STANDIN_PAGES_MAX];
  tpage *found;
  int i, count;

  count = StandInMissingPages((tgeo_header*)((uint8_t*)s->model + s->model->item_offsets[0]), NoPage, names);
  for (i=0;i<count;i++) {
    found = BorrowFindTexturePage(pages, size, names[i]);
    if (!found || !(s->pages[s->page_count] = (tpage*)malloc(PAGE_SIZE))) { continue; }
    memcpy(s->pages[s->page_count++], found, PAGE_SIZE);
  }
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

/* each animation drawn with its model, its frames finding the linked model as the chosen one's do */
static void ReadBrowse(stand_in *s, uint8_t *pages, size_t size) {
  eid_t names[STANDIN_BROWSE_MAX];
  entry *anim;
  int i, j, count;

  count = StandInModelAnims(pages, size, s->model->eid, names, STANDIN_BROWSE_MAX);
  for (i=0;i<count;i++) {
    if (!(anim = BorrowEntry(pages, size, names[i]))) { continue; }
    BorrowItemsToPointers(anim);
    for (j=0;j<anim->item_count;j++)
      ((svtx_frame*)anim->items[j])->tgeo = (eid_t)&s->pte;
    s->browse[s->browse_count++] = anim;
  }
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
  if (s->anim) {
    BorrowItemsToPointers(s->anim);
    s->model = BorrowEntry(pages, size, FirstFrame(s->anim)->tgeo);
  }
  if (s->model) {
    ReadPages(s, pages, size);
    ReadBrowse(s, pages, size);
  }
  free(pages);
  if (s->model)
    Close(s);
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

/* the level's own page, or one a player's model has already borrowed into it */
static nsd_pte *Probe(eid_t tpage) {
  nsd_pte *pte;
  int i;

  pte = NSProbeSafe(tpage);
  if (!ISERRORCODE(pte)) { return pte; }
  for (i=0;i<NS_TEXTURE_PAGE_COUNT;i++) {
    if (IsBorrowedSlot(&texture_pages[i]) && texture_pages[i].eid == tpage) { return texture_pages[i].pte; }
  }
  return 0;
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

static void Link(stand_in *s) {
  entry *linked;

  linked = BorrowCopyEntry(s->model);
  if (!linked) { return; }
  BorrowItemsToPointers(linked);
  if (!BorrowMissingPages(s, (tgeo_header*)linked->items[0])
    || !StandInLinkTextures((tgeo_header*)linked->items[0], Probe)) {
    free(linked);
    return;
  }
  StandInDrawBothSides((tgeo_header*)linked->items[0]);
  s->linked = linked;
  s->pte.entry = linked;
  s->pte.eid = linked->eid;
  FirstFrame(s->anim)->tgeo = (eid_t)&s->pte;
}

/* a level loaded (dying reloads it too) has page tables of its own, so links into the old ones are stale */
void StandInForgetLevel(void) {
  int i;

  for (i=0;i<SETTINGS_PLAYER_COUNT;i++) {
    free(stand_ins[i].linked);
    stand_ins[i].linked = 0;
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

static int32_t ModelScaleY(entry *tgeo) {
  return ((tgeo_header*)tgeo->items[0])->scale_y;
}

static entry *Browsed(stand_in *s, eid_t name) {
  int i;

  for (i=0;i<s->browse_count;i++) {
    if (s->browse[i]->eid == name) { return s->browse[i]; }
  }
  return 0;
}

/* the character's animation for what crash is doing; 0 for a model with no table */
static entry *MoveAnim(stand_in *s, int move) {
  char model[STANDIN_NAME_LENGTH+1];
  const char *name;

  SDL_strlcpy(model, NSEIDToString(s->model->eid), sizeof(model));
  name = StandInCharacterAnim(model, move);
  if (!name) { return 0; }
  return Browsed(s, NSStringToEID((char*)name));
}

/*
 * the animation shown and its frame: the one browsed to, playing; else the character's for
 * crash's move (StandInMoveFrame); else the chosen one's first frame
 */
static entry *ShownAnim(stand_in *s, entry *crash_anim, int crash_frame, svtx_frame **frame) {
  entry *anim;
  int move;

  if (s->browsing != STANDIN_NOT_BROWSING) {
    anim = s->browse[s->browsing];
    *frame = (svtx_frame*)anim->items[frames_elapsed % anim->item_count];
    return anim;
  }
  move = StandInCrashMove(NSEIDToString(crash_anim->eid));
  if ((anim = MoveAnim(s, move))) {
    *frame = (svtx_frame*)anim->items[StandInMoveFrame(move, crash_frame, crash_anim->item_count, anim->item_count,
      frames_elapsed)];
    return anim;
  }
  *frame = FirstFrame(s->anim);
  return s->anim;
}

/* on the floor where crash, standing, would be */
static void StandOnFloor(stand_in *s, svtx_frame *frame) {
  frame->y = StandInFloorY(frame, ModelScaleY(s->linked));
}

/* player 1's model steps to its next (step 1) or previous (step -1) animation */
void StandInBrowse(int step) {
  stand_in *s;

  s = &stand_ins[COOP_PLAYER_ONE];
  if (!s->linked) { return; }
  s->browsing = StandInBrowseStep(s->browsing, step, s->browse_count);
}

/* the animation player 1's model is browsed to, and which of how many; 0 if he isn't browsing */
int StandInBrowseText(char *text, size_t size) {
  stand_in *s;

  s = &stand_ins[COOP_PLAYER_ONE];
  if (!s->linked || s->browsing == STANDIN_NOT_BROWSING) { return 0; }
  return snprintf(text, size, "anim  %s %2d/%d", NSEIDToString(s->browse[s->browsing]->eid),
    s->browsing + 1, s->browse_count);
}

/* the player drawn as his model, standing where crash would, doing what crash is if it can; 0 if he's crash, or it can't be drawn here */
int StandInDraw(entry *crash_anim, int crash_frame, void *ot, gool_object *obj) {
  stand_in *s;
  svtx_frame *frame;
  entry *anim;
  int player_idx;

  player_idx = CoopPlayerIndex(obj);
  if (player_idx == COOP_NOT_A_PLAYER || !CoopLevelShowsOutfits(ns.ldat->lid)) { return 0; }
  s = Ready(player_idx);
  if (!s) { return 0; }
  if (s->sprite) {
    GoolSpriteTransform(obj, s->sprite, frames_elapsed % s->sprite->length, ot);
    return 1;
  }
  anim = ShownAnim(s, crash_anim, crash_frame, &frame);
  StandOnFloor(s, frame);
  if (anim->type == STANDIN_COLOURED_ANIM_TYPE)
    GfxTransformCvtx((cvtx_frame*)frame, ot, obj);
  else
    GfxTransformSvtxInOutfit(frame, ot, obj, 0);
  return 1;
}
