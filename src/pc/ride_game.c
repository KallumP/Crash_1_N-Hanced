/*
 * the ride in the game: what it has to ask the loaded level. see ride.h
 */
#include "ride.h"
#include "coop.h"
#include "globals.h"
#include "gfx.h"
#include "ns.h"
#include "settings.h"

#define RIDE_HOG_MODEL      "WH1hG" /* crash on the hog */
#define RIDE_STANDING_ANIM  "WW10V" /* crash standing at the level's start, his first frame stood still */

extern ns_struct ns;

static uint32_t rider_words[RIDE_FRAME_WORDS];
static uint32_t mount_words[RIDE_FRAME_WORDS];

static entry *EntryNamed(char *name) {
  eid_t eid;

  eid = NSStringToEID(name);
  return NSLookup(&eid);
}

static int IsHogModel(entry *tgeo) {
  return tgeo->eid == NSStringToEID(RIDE_HOG_MODEL);
}

static int Carried(gool_object *obj) {
  if (CoopPlayerIndex(obj) != COOP_PLAYER_ONE) { return 0; }
  return CoopPlayerTwoCarries(game_settings.two_players, ns.ldat->lid, pbak_state != 0);
}

/* player one on the hog, drawn on player two's shoulders as he runs; 0 if he isn't on it */
int RideDraw(entry *svtx, int frame_idx, void *ot, gool_object *obj) {
  svtx_frame *frame, *rider, *mount;
  entry *tgeo, *standing;
  tgeo_header *header;
  tgeo_polygon *polys;
  uint32_t phase;

  if (!Carried(obj)) { return 0; }
  frame = (svtx_frame*)svtx->items[frame_idx];
  tgeo = NSLookup(&frame->tgeo);
  if (ISERRORCODE(tgeo) || !IsHogModel(tgeo)) { return 0; }
  standing = EntryNamed(RIDE_STANDING_ANIM);
  if (ISERRORCODE(standing)) { return 0; }
  rider = (svtx_frame*)rider_words;
  mount = (svtx_frame*)mount_words;
  header = (tgeo_header*)tgeo->items[0];
  phase = (frame_idx * 0x1000) / svtx->item_count;
  polys = (tgeo_polygon*)tgeo->items[1];
  if (!RideRiderFrame(frame, (svtx_frame*)svtx->items[0], polys, header->poly_count, rider)) { return 0; }
  if (!RideMountFrame((svtx_frame*)standing->items[0], phase, mount)) { return 0; }
  GfxTransformSvtxInOutfit(rider, ot, obj, CoopOutfitOf(COOP_PLAYER_ONE));
  GfxTransformSvtxInOutfit(mount, ot, obj, CoopOutfitOf(COOP_PLAYER_TWO));
  return 1;
}
