/*
 * a player's shadow outlined in the game. see shadow_outline.h
 */
#include <string.h>
#include "shadow_outline.h"
#include "settings.h"
#include "coop.h"
#include "gool.h"
#include "gfx.h"
#include "ns.h"

#define RING_FRAME_WORDS  ((sizeof(svtx_frame) + SHADOW_OUTLINE_RING_VERTICES*sizeof(svtx_vertex) + 3) / 4)
#define RING_HEADER_WORDS ((sizeof(tgeo_header) + sizeof(tgeo_texinfo) + 3) / 4)
#define RING_ENTRY_WORDS  ((sizeof(entry) + 2*sizeof(uint8_t*) + 3) / 4)

static uint32_t ring_frame_words[RING_FRAME_WORDS], ring_header_words[RING_HEADER_WORDS];
static uint32_t ring_entry_words[RING_ENTRY_WORDS];
static tgeo_polygon ring_polys[SHADOW_OUTLINE_RING_POLYS];
static nsd_pte ring_pte;

/* the ring's model, found by its frame as a stand-in's is (by a page table entry of its own) */
static svtx_frame *Ring(const svtx_frame *shadow, int32_t scale) {
  svtx_frame *ring;
  entry *model;

  ring = (svtx_frame*)ring_frame_words;
  model = (entry*)ring_entry_words;
  ShadowOutlineRing(shadow, ring, ring_polys);
  ShadowOutlineHeader((tgeo_header*)ring_header_words, scale);
  model->eid = shadow->tgeo;
  model->item_count = 2;
  model->items[0] = (uint8_t*)ring_header_words;
  model->items[1] = (uint8_t*)ring_polys;
  ring_pte.entry = model;
  ring_pte.eid = model->eid;
  ring->tgeo = (eid_t)&ring_pte;
  return ring;
}

/* the outline of a shadow (obj, drawn as svtx's frame_idx), if it's outlined: a yellow ring round it */
void ShadowOutlineDraw(entry *svtx, int frame_idx, void *ot, gool_object *obj) {
  svtx_frame *shadow;
  entry *model;

  if (!obj->global || !obj->parent) { return; }
  if (!ShadowOutlined(game_settings.shadow_outline, NSEIDToString(obj->global->eid), CoopIsPlayer(obj->parent),
    obj->parent->status_a & 1)) { return; }
  shadow = (svtx_frame*)svtx->items[frame_idx];
  model = NSLookup(&shadow->tgeo);
  if (ISERRORCODE(model)) { return; }
  GfxTransformSvtx(Ring(shadow, ((tgeo_header*)model->items[0])->scale_y), ot, obj);
}
