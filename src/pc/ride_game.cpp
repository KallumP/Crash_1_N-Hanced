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
#include "math.h"
#include "ns.h"
#include "settings.h"
#include "standin.h"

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
  int frame_idx;

  run = Borrowed()->run;
  if (!run) { return 0; }
  frame_idx = RideRunFrame(hog_frame_idx, hog_frame_count, run->item_count);
  return CopyFrame(reinterpret_cast<svtx_frame*>(run->items[frame_idx]), mount);
}

static int Spinning(svtx_frame *mount) {
  entry *spin;
  svtx_frame *frame;

  spin = Borrowed()->spin;
  if (!spin || !SpinModel()) { return 0; }
  frame = reinterpret_cast<svtx_frame*>(spin->items[frames_elapsed % spin->item_count]);
  if (!RideTurn(frame, frames_elapsed * RIDE_SPIN_STEP, mount)) { return 0; }
  mount->tgeo = (eid_t)&spin_model.pte;
  return 1;
}

/* player two spins until player one has climbed on, then runs */
static int Mount(int stage, int hog_frame_idx, int hog_frame_count, svtx_frame *mount) {
  if (stage != RIDE_RIDING && Spinning(mount)) { return 1; }
  return Running(hog_frame_idx, hog_frame_count, mount);
}

/* 0 if player two can't be drawn; as crash, his frame goes in mount */
static int PrepareCarrier(entry *svtx, int frame_idx, svtx_frame *mount) {
  return StandInTakesPlaceOf(COOP_PLAYER_TWO) || Mount(Stage(svtx), frame_idx, svtx->item_count, mount);
}

static void DrawCarrier(entry *svtx, int frame_idx, svtx_frame *mount, void *ot, gool_object *obj) {
  if (StandInTakesPlaceOf(COOP_PLAYER_TWO))
    StandInDrawAs(COOP_PLAYER_TWO, svtx, frame_idx, ot, obj);
  else
    GfxTransformSvtxInOutfit(mount, ot, obj, CoopOutfitOf(COOP_PLAYER_TWO));
}

static int Dying(entry *svtx) {
  return StandInCrashMove(NSEIDToString(svtx->eid)) == STANDIN_MOVE_DEATH;
}

/* how far crash is flung from his seat in this frame, in world units */
static ride_fling Flung(entry *svtx, int frame_idx) {
  svtx_frame *frame, *first;
  tgeo_header *header;
  tgeo_polygon *polys;
  entry *tgeo;
  ride_fling flung = { 0, 0 };

  if (!Dying(svtx)) { return flung; }
  frame = reinterpret_cast<svtx_frame*>(svtx->items[frame_idx]);
  first = reinterpret_cast<svtx_frame*>(svtx->items[0]);
  tgeo = NSLookup(&frame->tgeo);
  header = reinterpret_cast<tgeo_header*>(tgeo->items[0]);
  polys = reinterpret_cast<tgeo_polygon*>(tgeo->items[1]);
  flung = RideFlung(frame, first, polys, header->poly_count);
  flung.up = flung.up * (int32_t)header->scale_y / STANDIN_WORLD_UNIT;
  flung.forward = flung.forward * (int32_t)header->scale_z / STANDIN_WORLD_UNIT;
  return flung;
}

/* there from the level's start, as it can't stand by the hog and climb on; flung off as crash is */
static void DrawModelRiding(int32_t mount_top, entry *svtx, int frame_idx, void *ot, gool_object *obj) {
  int32_t bottom, height, forward;
  vec full_scale, seat;
  ride_fling flung;

  full_scale = obj->scale;
  seat = obj->trans;
  flung = Flung(svtx, frame_idx);
  bottom = StandInRiderBottomY(COOP_PLAYER_ONE);
  height = StandInPlayerTopY(COOP_PLAYER_ONE) - bottom;
  obj->scale.x = RideRiderScale(full_scale.x, height);
  obj->scale.y = RideRiderScale(full_scale.y, height);
  obj->scale.z = RideRiderScale(full_scale.z, height);
  forward = StandInAtScale(flung.forward, full_scale.z);
  obj->trans.x += (int32_t)((int64_t)forward * msin(obj->rot.x) >> 12);
  obj->trans.z += (int32_t)((int64_t)forward * mcos(obj->rot.x) >> 12);
  obj->trans.y += StandInAtScale(mount_top, full_scale.y) - StandInAtScale(bottom, obj->scale.y);
  obj->trans.y += StandInAtScale(RideFallY(flung.up, mount_top), full_scale.y);
  StandInDrawRiding(COOP_PLAYER_ONE, svtx, frame_idx, ot, obj);
  obj->trans = seat;
  obj->scale = full_scale;
}

/* crash in rider seated on player two's model, as far as he's climbed on; how far to lift him to its top */
static int32_t SeatCrashOnModel(svtx_frame *rider, uint32_t seat_share, entry *svtx, int frame_idx, gool_object *obj) {
  int32_t mount_top;

  mount_top = StandInCarrierSeatY(COOP_PLAYER_TWO, svtx, frame_idx, obj);
  RideSeatRider(rider, 0, seat_share);
  return StandInAtScale(RideLiftY(mount_top, seat_share), obj->scale.y);
}

/* crash without his hog, on player two */
static int DrawCrashRiding(entry *svtx, int frame_idx, entry *tgeo, void *ot, gool_object *obj) {
  svtx_frame *frame, *first, *rider;
  tgeo_header *header;
  tgeo_polygon *polys;
  uint32_t seat_share;
  int32_t lift;

  frame = reinterpret_cast<svtx_frame*>(svtx->items[frame_idx]);
  first = reinterpret_cast<svtx_frame*>(svtx->items[0]);
  rider = reinterpret_cast<svtx_frame*>(rider_words);
  header = reinterpret_cast<tgeo_header*>(tgeo->items[0]);
  polys = reinterpret_cast<tgeo_polygon*>(tgeo->items[1]);
  if (!RideRiderFrame(frame, first, polys, header->poly_count, rider)) { return 0; }
  seat_share = RideSeatShare(Stage(svtx), frame_idx, svtx->item_count);
  lift = 0;
  if (StandInTakesPlaceOf(COOP_PLAYER_TWO))
    lift = SeatCrashOnModel(rider, seat_share, svtx, frame_idx, obj);
  else
    RideSeatRider(rider, RIDE_SEAT_Y, seat_share);
  obj->trans.y += lift;
  GfxTransformSvtxInOutfit(rider, ot, obj, CoopOutfitOf(COOP_PLAYER_ONE));
  obj->trans.y -= lift;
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

  hog_alone = reinterpret_cast<svtx_frame*>(mount_words);
  first = reinterpret_cast<svtx_frame*>(svtx->items[0]);
  header = reinterpret_cast<tgeo_header*>(tgeo->items[0]);
  polys = reinterpret_cast<tgeo_polygon*>(tgeo->items[1]);
  if (RideHogFrame(frame, first, polys, header->poly_count, hog_alone))
    GfxTransformSvtx(hog_alone, ot, obj);
}

static int32_t HogBackTopY(entry *svtx, svtx_frame *frame, entry *tgeo) {
  svtx_frame *first;
  tgeo_header *header;
  tgeo_polygon *polys;
  int32_t back;

  first = reinterpret_cast<svtx_frame*>(svtx->items[0]);
  header = reinterpret_cast<tgeo_header*>(tgeo->items[0]);
  polys = reinterpret_cast<tgeo_polygon*>(tgeo->items[1]);
  back = RideHogBackY(frame, first, polys, header->poly_count);
  return back * header->scale_y / STANDIN_WORLD_UNIT;
}

/* playing alone, his model on the hog; 0 if he's crash, who's one model with it */
static int DrawModelOnHog(entry *svtx, int frame_idx, entry *tgeo, void *ot, gool_object *obj) {
  svtx_frame *frame;
  int32_t mount_top;

  if (CoopShownPlayer(obj) != COOP_PLAYER_ONE || !StandInTakesPlaceOf(COOP_PLAYER_ONE)) { return 0; }
  frame = reinterpret_cast<svtx_frame*>(svtx->items[frame_idx]);
  mount_top = Dying(svtx) ? RIDE_HOG_BACK_Y : HogBackTopY(svtx, frame, tgeo); /* flung from where it sat */
  DrawModelRiding(mount_top, svtx, frame_idx, ot, obj);
  DrawHogAlone(svtx, frame, tgeo, ot, obj);
  return 1;
}

/* in co-op, player one on player two; on the hog if player two can't be drawn */
static int DrawPlayerOneCarried(entry *svtx, int frame_idx, entry *tgeo, void *ot, gool_object *obj) {
  svtx_frame *mount;

  mount = reinterpret_cast<svtx_frame*>(mount_words);
  if (!PrepareCarrier(svtx, frame_idx, mount)) { return DrawModelOnHog(svtx, frame_idx, tgeo, ot, obj); }
  if (StandInTakesPlaceOf(COOP_PLAYER_ONE))
    DrawModelRiding(StandInCarrierSeatY(COOP_PLAYER_TWO, svtx, frame_idx, obj), svtx, frame_idx, ot, obj);
  else if (!DrawCrashRiding(svtx, frame_idx, tgeo, ot, obj))
    return 0;
  DrawCarrier(svtx, frame_idx, mount, ot, obj);
  return 1;
}

/* 0 if crash's own animation should be drawn as it is */
int RideDraw(entry *svtx, int frame_idx, void *ot, gool_object *obj) {
  svtx_frame *frame;
  entry *tgeo;

  if (!RideIsHogLevel(ns.ldat->lid) || CoopPlayerIndex(obj) != COOP_PLAYER_ONE) { return 0; }
  frame = reinterpret_cast<svtx_frame*>(svtx->items[frame_idx]);
  tgeo = NSLookup(&frame->tgeo);
  if (ISERRORCODE(tgeo) || !IsHogModel(tgeo)) { return 0; }
  if (CoopIsCarried(obj)) { return DrawPlayerOneCarried(svtx, frame_idx, tgeo, ot, obj); }
  return DrawModelOnHog(svtx, frame_idx, tgeo, ot, obj);
}

static int DrawCarrierAlone(entry *svtx, int frame_idx, void *ot, gool_object *obj) {
  svtx_frame *mount;

  mount = reinterpret_cast<svtx_frame*>(mount_words);
  if (!PrepareCarrier(svtx, frame_idx, mount)) { return 0; }
  DrawCarrier(svtx, frame_idx, mount, ot, obj);
  return 1;
}

/*
 * what player one rides on the hog levels, without him: all there is of him
 * to draw when the level is seen through his eyes (firstperson.h). his hog,
 * or in co-op player two; nothing while his model isn't the one with the hog
 */
void RideDrawMountAlone(entry *svtx, int frame_idx, void *ot, gool_object *obj) {
  svtx_frame *frame;
  entry *tgeo;

  frame = reinterpret_cast<svtx_frame*>(svtx->items[frame_idx]);
  tgeo = NSLookup(&frame->tgeo);
  if (ISERRORCODE(tgeo) || !IsHogModel(tgeo)) { return; }
  if (CoopIsCarried(obj) && DrawCarrierAlone(svtx, frame_idx, ot, obj)) { return; }
  DrawHogAlone(svtx, frame, tgeo, ot, obj);
}
