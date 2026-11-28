/*
 * the ride in the game: what it has to ask the loaded level. see ride.h
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ride.h"
#include "coop.h"
#include "globals.h"
#include "gfx.h"
#include "ns.h"
#include "settings.h"

#define RIDE_HOG_MODEL "WH1hG" /* crash on the hog */
#define RIDE_RUN_ANIM  "WiWaV" /* crash's run, drawn with his model (WillG), which the hog levels have too */
#define RIDE_RUN_LEVEL LID_NSANITYBEACH /* the hog levels don't have his run: this level does */

extern ns_struct ns;

static uint32_t rider_words[RIDE_FRAME_WORDS];
static uint32_t mount_words[RIDE_FRAME_WORDS];

typedef struct {
  int tried;
  entry *anim; /* 0 if it couldn't be read */
} ride_run;

static ride_run run;

static uint8_t *ReadFile(char *filename, long offset, size_t *size) {
  FILE *file;
  uint8_t *data;
  long end;

  file = fopen(filename, "rb");
  if (!file) { return 0; }
  fseek(file, 0, SEEK_END);
  end = ftell(file);
  if (end <= offset) { fclose(file); return 0; }
  *size = end - offset;
  data = (uint8_t*)malloc(*size);
  if (data) {
    fseek(file, offset, SEEK_SET);
    if (fread(data, 1, *size, file) != *size) { free(data); data = 0; }
  }
  fclose(file);
  return data;
}

static long PagesOffset() {
  uint8_t *data;
  size_t size;
  long offset;

  data = ReadFile(NSGetFilename(0, RIDE_RUN_LEVEL), 0, &size);
  if (!data) { return -1; }
  offset = size < sizeof(nsd) ? -1 : (long)((nsd*)data)->pages_offset * SECTOR_SIZE;
  free(data);
  return offset;
}

/* a copy of the run's entry, its items still offsets from its start */
static entry *ReadRun() {
  uint8_t *pages;
  entry *found, *copy;
  size_t size, entry_size;
  long offset;

  offset = PagesOffset();
  if (offset < 0) { return 0; }
  pages = ReadFile(NSGetFilename(1, RIDE_RUN_LEVEL), offset, &size);
  if (!pages) { return 0; }
  copy = 0;
  found = RideFindEntry(pages, size, NSStringToEID(RIDE_RUN_ANIM));
  if (found && found->item_count > 0 && found->item_count < ENTRY_ITEMS_MAX) {
    entry_size = found->item_offsets[found->item_count];
    if ((uint8_t*)found + entry_size <= pages + size && (copy = (entry*)malloc(entry_size)))
      memcpy(copy, found, entry_size);
  }
  free(pages);
  return copy;
}

static entry *Run() {
  if (!run.tried) {
    run.tried = 1;
    run.anim = ReadRun();
  }
  return run.anim;
}

static svtx_frame *RunFrame(entry *anim, int idx) {
  return (svtx_frame*)((uint8_t*)anim + anim->item_offsets[idx]);
}

static int IsHogModel(entry *tgeo) {
  return tgeo->eid == NSStringToEID(RIDE_HOG_MODEL);
}

static int Carried(gool_object *obj) {
  if (CoopPlayerIndex(obj) != COOP_PLAYER_ONE) { return 0; }
  return CoopPlayerTwoCarries(game_settings.two_players, ns.ldat->lid, pbak_state != 0);
}

/* drawn from a copy: drawing turns a frame's model name into the loaded level's own pointer to it */
static int CopyRunFrame(svtx_frame *from, svtx_frame *to) {
  if (from->length > RIDE_MAX_VERTICES) { return 0; }
  memcpy(to, from, sizeof(svtx_frame) + from->length*sizeof(svtx_vertex));
  return 1;
}

/* player one on the hog, drawn on player two's shoulders as he runs; 0 if he isn't on it */
int RideDraw(entry *svtx, int frame_idx, void *ot, gool_object *obj) {
  svtx_frame *frame, *rider, *mount;
  entry *tgeo, *anim;
  tgeo_header *header;
  tgeo_polygon *polys;
  int run_idx;

  if (!Carried(obj) || !(anim = Run())) { return 0; }
  frame = (svtx_frame*)svtx->items[frame_idx];
  tgeo = NSLookup(&frame->tgeo);
  if (ISERRORCODE(tgeo) || !IsHogModel(tgeo)) { return 0; }
  rider = (svtx_frame*)rider_words;
  mount = (svtx_frame*)mount_words;
  header = (tgeo_header*)tgeo->items[0];
  polys = (tgeo_polygon*)tgeo->items[1];
  if (!RideRiderFrame(frame, (svtx_frame*)svtx->items[0], polys, header->poly_count, RIDE_SEATED, rider)) { return 0; }
  run_idx = RideRunFrame(frame_idx, svtx->item_count, anim->item_count);
  if (!CopyRunFrame(RunFrame(anim, run_idx), mount)) { return 0; }
  GfxTransformSvtxInOutfit(rider, ot, obj, CoopOutfitOf(COOP_PLAYER_ONE));
  GfxTransformSvtxInOutfit(mount, ot, obj, CoopOutfitOf(COOP_PLAYER_TWO));
  return 1;
}
