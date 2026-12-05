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
static uint32_t hog_words[RIDE_FRAME_WORDS];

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
  if (spin_model.model && spin_model.level == ns.nsd) { return spin_model.model; }
  free(spin_model.model);
  spin_model.model = 0;
  model = BorrowCopyEntry(borrowed.spin_model);
  if (!model) { return 0; }
  BorrowItemsToPointers(model);
  TgeoOnLoad(model);
  spin_model.model = model;
  spin_model.level = ns.nsd;
  spin_model.pte.entry = model;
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

/* the ridden frame and what it's drawn with */
typedef struct {
  entry *svtx;
  int frame_idx;
  svtx_frame *frame;
  tgeo_header *header;
  tgeo_polygon *polys;
  int stage;
  uint32_t seat_share;
} ridden;

/* the seat, from the hog's units to the world's, raised so the model's feet are on it, not crash's */
static void SeatInWorld(const int32_t seat[3], const tgeo_header *header, int32_t at[3]) {
  at[0] = seat[0] * header->scale_x / STANDIN_WORLD_UNIT;
  at[1] = seat[1] * header->scale_y / STANDIN_WORLD_UNIT
    - STANDIN_CRASH_FEET_Y * STANDIN_CRASH_SCALE / STANDIN_WORLD_UNIT;
  at[2] = seat[2] * header->scale_z / STANDIN_WORLD_UNIT;
}

/* player one, his hog folded away, drawn as crash on the mount's shoulders */
static int RiderAsCrash(ridden *r, int32_t rise, void *ot, gool_object *obj) {
  svtx_frame *rider;

  rider = (svtx_frame*)rider_words;
  if (!RideRiderFrame(r->frame, (svtx_frame*)r->svtx->items[0], r->polys, r->header->poly_count, r->seat_share, rider))
    return 0;
  rider->y += rise * STANDIN_WORLD_UNIT / r->header->scale_y;
  GfxTransformSvtxInOutfit(rider, ot, obj, CoopOutfitOf(COOP_PLAYER_ONE));
  return 1;
}

/* player one drawn as his model, standing on the mount's shoulders */
static int RiderAsModel(ridden *r, int32_t rise, void *ot, gool_object *obj) {
  int32_t seat[3], at[3];

  if (!RideSeat(r->frame, (svtx_frame*)r->svtx->items[0], r->polys, r->header->poly_count, r->seat_share, seat))
    return 0;
  RideLift(r->seat_share, &seat[1], &seat[2]);
  SeatInWorld(seat, r->header, at);
  at[1] += rise;
  return StandInDrawAt(COOP_PLAYER_ONE, STANDIN_MOVE_IDLE, r->frame_idx, r->svtx->item_count, at, ot, obj);
}

/* player two drawn as his model: spinning until player one has climbed on, then running */
static int MountAsModel(ridden *r, void *ot, gool_object *obj) {
  static const int32_t here[3] = { 0, 0, 0 };
  int move;

  move = r->stage == RIDE_RIDING ? STANDIN_MOVE_RUN : STANDIN_MOVE_SPIN;
  return StandInDrawAt(COOP_PLAYER_TWO, move, r->frame_idx, r->svtx->item_count, here, ot, obj);
}

static int MountAsCrash(ridden *r, void *ot, gool_object *obj) {
  svtx_frame *mount;

  mount = (svtx_frame*)mount_words;
  if (!Mount(r->stage, r->frame_idx, r->svtx->item_count, mount)) { return 0; }
  GfxTransformSvtxInOutfit(mount, ot, obj, CoopOutfitOf(COOP_PLAYER_TWO));
  return 1;
}

/* player one on the hog, drawn on player two's shoulders as he runs, each as crash or his model; a mount taller than
   crash lifts the rider higher */
static int Carried(ridden *r, void *ot, gool_object *obj) {
  int32_t rise;

  int mounted;

  mounted = StandInIsShown(COOP_PLAYER_TWO) ? MountAsModel(r, ot, obj) : MountAsCrash(r, ot, obj);
  if (!mounted) { return 0; }
  rise = StandInRise(COOP_PLAYER_TWO) * (int32_t)r->seat_share / RIDE_SEATED;
  if (StandInIsShown(COOP_PLAYER_ONE)) { return RiderAsModel(r, rise, ot, obj); }
  return RiderAsCrash(r, rise, ot, obj);
}

/* the player on the hog drawn as his model, riding it in crash's place */
static int RiddenByModel(ridden *r, int player_idx, void *ot, gool_object *obj) {
  svtx_frame *hog, *first;
  int32_t seat[3], at[3];

  hog = (svtx_frame*)hog_words;
  first = (svtx_frame*)r->svtx->items[0];
  if (!StandInIsShown(player_idx)) { return 0; }
  if (!RideHogFrame(r->frame, first, r->polys, r->header->poly_count, hog)) { return 0; }
  if (!RideSeat(r->frame, first, r->polys, r->header->poly_count, r->seat_share, seat)) { return 0; }
  SeatInWorld(seat, r->header, at);
  GfxTransformSvtx(hog, ot, obj);
  return StandInDrawAt(player_idx, STANDIN_MOVE_IDLE, r->frame_idx, r->svtx->item_count, at, ot, obj);
}

/* crash on the hog drawn otherwise than as he is: carried in co-op, or as a player's model; 0 if he isn't */
int RideDraw(entry *svtx, int frame_idx, void *ot, gool_object *obj) {
  ridden r;
  entry *tgeo;

  r.svtx = svtx;
  r.frame_idx = frame_idx;
  r.frame = (svtx_frame*)svtx->items[frame_idx];
  tgeo = NSLookup(&r.frame->tgeo);
  if (ISERRORCODE(tgeo) || !IsHogModel(tgeo)) { return 0; }
  r.header = (tgeo_header*)tgeo->items[0];
  r.polys = (tgeo_polygon*)tgeo->items[1];
  r.stage = Stage(svtx);
  r.seat_share = RideSeatShare(r.stage, frame_idx, svtx->item_count);
  if (CoopIsCarried(obj)) { return Carried(&r, ot, obj); }
  return RiddenByModel(&r, CoopPlayerIndex(obj), ot, obj);
}
