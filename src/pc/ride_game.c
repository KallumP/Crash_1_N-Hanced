/*
 * the ride in the game: what it has to ask the loaded level. see ride.h
 */
#include <stdlib.h>
#include <string.h>
#include "ride.h"
#include "borrow.h"
#include "coop.h"
#include "globals.h"
#include "gfx.h"
#include "ns.h"
#include "settings.h"

#define RIDE_HOG_MODEL     "WH1hG" /* crash on the hog */
#define HOG_STANDING_BY_1  "WH5hV" /* crash standing by the hog at the level's start */
#define HOG_STANDING_BY_2  "WH6hV"
#define HOG_CLIMBING_ON    "WH7hV" /* crash jumping on */

/* the hog levels don't have these: this level does */
#define RIDE_SOURCE_LEVEL  LID_NSANITYBEACH
#define RIDE_RUN_ANIM      "WiWaV" /* crash's run, drawn with his model (WillG), which the hog levels have too */
#define RIDE_SPIN_ANIM     "WiBlV" /* crash's spin */
#define RIDE_SPIN_MODEL    "WiBlG" /* the spin's blur, textured from his own page (WillT), which they have */
#define RIDE_SPIN_STEP     0x180   /* how far he turns each frame he spins */

extern ns_struct ns;
extern int frames_elapsed;

static uint32_t rider_words[RIDE_FRAME_WORDS];
static uint32_t mount_words[RIDE_FRAME_WORDS];

typedef struct {
  int tried;
  entry *run;        /* 0 for any that couldn't be read */
  entry *spin;
  entry *spin_model; /* as read: its texture pages still named, its items still offsets */
} ride_borrowed;

/* the spin model, its texture pages found in the loaded level, and a page table entry the spin's frames find it by */
typedef struct {
  entry *model;
  nsd_pte pte;
  nsd *level;
} ride_spin_model;

static ride_borrowed borrowed;
static ride_spin_model spin_model;

static entry *Borrow(uint8_t *pages, size_t size, char *name) {
  return BorrowEntry(pages, size, NSStringToEID(name));
}

static entry *BorrowAnimation(uint8_t *pages, size_t size, char *name) {
  entry *en;

  if ((en = Borrow(pages, size, name)))
    BorrowItemsToPointers(en);
  return en;
}

static void ReadBorrowed() {
  uint8_t *pages;
  size_t size;

  pages = BorrowLevelPages(RIDE_SOURCE_LEVEL, &size);
  if (!pages) { return; }
  borrowed.run = BorrowAnimation(pages, size, RIDE_RUN_ANIM);
  borrowed.spin = BorrowAnimation(pages, size, RIDE_SPIN_ANIM);
  borrowed.spin_model = Borrow(pages, size, RIDE_SPIN_MODEL);
  free(pages);
}

static ride_borrowed *Borrowed() {
  if (!borrowed.tried) {
    borrowed.tried = 1;
    ReadBorrowed();
  }
  return &borrowed;
}

/* each level finds the model's texture pages in its own page table */
static entry *SpinModel() {
  entry *model;

  if (!Borrowed()->spin_model) { return 0; }
  if (spin_model.model && spin_model.level == ns.nsd_ptr) { return spin_model.model; }
  free(spin_model.model);
  spin_model.model = 0;
  model = BorrowCopyEntry(borrowed.spin_model);
  if (!model) { return 0; }
  BorrowItemsToPointers(model);
  TgeoOnLoad(model);
  spin_model.model = model;
  spin_model.level = ns.nsd_ptr;
  spin_model.pte.entry_ptr = model;
  spin_model.pte.eid = model->eid;
  return model;
}

static int IsHogModel(entry *tgeo) {
  return tgeo->eid == NSStringToEID(RIDE_HOG_MODEL);
}

static int Stage(entry *svtx) {
  if (svtx->eid == NSStringToEID(HOG_STANDING_BY_1) || svtx->eid == NSStringToEID(HOG_STANDING_BY_2))
    return RIDE_STANDING_BY;
  if (svtx->eid == NSStringToEID(HOG_CLIMBING_ON)) { return RIDE_CLIMBING_ON; }
  return RIDE_RIDING;
}

/* drawn from a copy: drawing turns a frame's model name into the loaded level's own pointer to it */
static int CopyFrame(svtx_frame *from, svtx_frame *to) {
  if (from->length > RIDE_MAX_VERTICES) { return 0; }
  memcpy(to, from, sizeof(svtx_frame) + from->length*sizeof(svtx_vertex));
  return 1;
}

static int Running(int hog_frame_idx, int hog_frame_count, svtx_frame *mount) {
  entry *run;

  run = Borrowed()->run;
  if (!run) { return 0; }
  return CopyFrame((svtx_frame*)run->items[RideRunFrame(hog_frame_idx, hog_frame_count, run->item_count)], mount);
}

static int Spinning(svtx_frame *mount) {
  entry *spin;
  svtx_frame *frame;

  spin = Borrowed()->spin;
  if (!spin || !SpinModel()) { return 0; }
  frame = (svtx_frame*)spin->items[frames_elapsed % spin->item_count];
  if (!RideTurn(frame, frames_elapsed * RIDE_SPIN_STEP, mount)) { return 0; }
  mount->tgeo = (eid_t)&spin_model.pte;
  return 1;
}

/* player two spins until player one has climbed on, then runs */
static int Mount(int stage, int hog_frame_idx, int hog_frame_count, svtx_frame *mount) {
  if (stage != RIDE_RIDING && Spinning(mount)) { return 1; }
  return Running(hog_frame_idx, hog_frame_count, mount);
}

/* player one on the hog, drawn on player two's shoulders as he runs; 0 if he isn't on it */
int RideDraw(entry *svtx, int frame_idx, void *ot, gool_object *obj) {
  svtx_frame *frame, *rider, *mount;
  entry *tgeo;
  tgeo_header *header;
  tgeo_polygon *polys;
  uint32_t seat_share;
  int stage;

  if (!CoopIsCarried(obj)) { return 0; }
  frame = (svtx_frame*)svtx->items[frame_idx];
  tgeo = NSLookup(&frame->tgeo);
  if (ISERRORCODE(tgeo) || !IsHogModel(tgeo)) { return 0; }
  rider = (svtx_frame*)rider_words;
  mount = (svtx_frame*)mount_words;
  header = (tgeo_header*)tgeo->items[0];
  polys = (tgeo_polygon*)tgeo->items[1];
  stage = Stage(svtx);
  seat_share = RideSeatShare(stage, frame_idx, svtx->item_count);
  if (!RideRiderFrame(frame, (svtx_frame*)svtx->items[0], polys, header->poly_count, seat_share, rider)) { return 0; }
  if (!Mount(stage, frame_idx, svtx->item_count, mount)) { return 0; }
  GfxTransformSvtxInOutfit(rider, ot, obj, CoopOutfitOf(COOP_PLAYER_ONE));
  GfxTransformSvtxInOutfit(mount, ot, obj, CoopOutfitOf(COOP_PLAYER_TWO));
  return 1;
}

static void DrawHogAlone(
  entry *svtx,
  svtx_frame *frame,
  entry *tgeo,
  void *ot,
  gool_object *obj) {
  svtx_frame *hog_alone, *first;
  tgeo_header *header;
  tgeo_polygon *polys;

  hog_alone = (svtx_frame*)mount_words;
  first = (svtx_frame*)svtx->items[0];
  header = (tgeo_header*)tgeo->items[0];
  polys = (tgeo_polygon*)tgeo->items[1];
  if (RideHogFrame(frame, first, polys, header->poly_count, hog_alone))
    GfxTransformSvtx(hog_alone, ot, obj);
}

static void DrawCarrierAlone(entry *svtx, int frame_idx, void *ot, gool_object *obj) {
  svtx_frame *mount;

  mount = (svtx_frame*)mount_words;
  if (Mount(Stage(svtx), frame_idx, svtx->item_count, mount))
    GfxTransformSvtxInOutfit(mount, ot, obj, CoopOutfitOf(COOP_PLAYER_TWO));
}

/*
 * what player one rides on the hog levels, without him: all there is of him
 * to draw when the level is seen through his eyes (firstperson.h). his hog,
 * or in co-op player two; nothing while his model isn't the one with the hog
 */
void RideDrawMountAlone(entry *svtx, int frame_idx, void *ot, gool_object *obj) {
  svtx_frame *frame;
  entry *tgeo;

  frame = (svtx_frame*)svtx->items[frame_idx];
  tgeo = NSLookup(&frame->tgeo);
  if (ISERRORCODE(tgeo) || !IsHogModel(tgeo)) { return; }
  if (CoopIsCarried(obj))
    DrawCarrierAlone(svtx, frame_idx, ot, obj);
  else
    DrawHogAlone(svtx, frame, tgeo, ot, obj);
}
