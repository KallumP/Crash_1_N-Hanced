/*
 * stand-ins in the game: borrowing a player's model and drawing it. see standin.h
 */
#include <stdlib.h>
#include <string.h>
#include "standin.h"
#include "borrow.h"
#include "coop.h"
#include "gfx.h"
#include "settings.h"
#include "formats/svtx.h"

extern ns_struct ns;

typedef struct {
  player_model read_for; /* the setting it was borrowed for */
  int tried;
  entry *anim;           /* 0 if it couldn't be borrowed */
  entry *model;          /* as read: its texture pages still named, its items still offsets */
  entry *linked;         /* the model, its textures linked to this level's pages; 0 if it hasn't them all */
  int link_tried;        /* in this level */
  nsd_pte pte;           /* the anim's frames find the linked model by it */
} stand_in;

static stand_in stand_ins[SETTINGS_PLAYER_COUNT];

static void Forget(stand_in *s) {
  free(s->anim);
  free(s->model);
  free(s->linked);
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

static void Read(stand_in *s, const player_model *model) {
  uint8_t *pages;
  size_t size;

  pages = BorrowLevelPages(model->lid, &size);
  if (!pages) { return; }
  s->anim = BorrowEntry(pages, size, NSStringToEID((char*)model->anim));
  if (s->anim) {
    BorrowItemsToPointers(s->anim);
    s->model = BorrowEntry(pages, size, FirstFrame(s->anim)->tgeo);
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
  if (s->tried && memcmp(&s->read_for, model, sizeof(*model)) == 0) { return s; }
  Forget(s);
  s->tried = 1;
  s->read_for = *model;
  if (!StandInIsCrash(model))
    Read(s, model);
  return s;
}

static nsd_pte *Probe(eid_t tpage) {
  nsd_pte *pte;

  pte = NSProbeSafe(tpage);
  return ISERRORCODE(pte) ? 0 : pte;
}

static void Link(stand_in *s) {
  entry *linked;

  linked = BorrowCopyEntry(s->model);
  if (!linked) { return; }
  BorrowItemsToPointers(linked);
  if (!StandInLinkTextures((tgeo_header*)linked->items[0], Probe)) {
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
  }
}

static stand_in *Ready(int player_idx) {
  stand_in *s;

  s = Borrowed(player_idx);
  if (!s->anim || !s->model) { return 0; }
  if (!s->link_tried) {
    s->link_tried = 1;
    Link(s);
  }
  return s->linked ? s : 0;
}

/* the player drawn as his model; 0 if he's crash, or it can't be drawn here */
int StandInDraw(void *ot, gool_object *obj) {
  stand_in *s;
  int player_idx;

  player_idx = CoopPlayerIndex(obj);
  if (player_idx == COOP_NOT_A_PLAYER || !CoopLevelShowsOutfits(ns.ldat->lid)) { return 0; }
  s = Ready(player_idx);
  if (!s) { return 0; }
  GfxTransformSvtxInOutfit(FirstFrame(s->anim), ot, obj, 0);
  return 1;
}
