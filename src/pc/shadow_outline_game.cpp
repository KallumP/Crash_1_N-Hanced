/*
 * a player's shadow outlined in the game. see shadow_outline.h
 */
#include "shadow_outline.h"
#include "made_model.h"
#include "settings.h"
#include "coop.h"
#include "gool.h"
#include "gfx.h"
#include "ns.h"

#define RING_FRAME_WORDS  ((sizeof(svtx_frame) + SHADOW_OUTLINE_RING_VERTICES*sizeof(svtx_vertex) + 3) / 4)
#define RING_HEADER_WORDS ((sizeof(tgeo_header) + sizeof(tgeo_texinfo) + 3) / 4)

static uint32_t ring_frame_words[RING_FRAME_WORDS], ring_header_words[RING_HEADER_WORDS];
static tgeo_polygon ring_polys[SHADOW_OUTLINE_RING_POLYS];
static made_model ring_model;

static svtx_frame *Ring(const svtx_frame *shadow, int32_t scale) {
  svtx_frame *ring;
  tgeo_header *header;

  ring = reinterpret_cast<svtx_frame*>(ring_frame_words);
  header = reinterpret_cast<tgeo_header*>(ring_header_words);
  ShadowOutlineRing(shadow, ring, ring_polys);
  ShadowOutlineHeader(header, scale);
  MadeModelGiveTo(ring, &ring_model, header, ring_polys);
  return ring;
}

/* the outline of a shadow (obj, drawn as svtx's frame_idx), if it's outlined: a faint yellow ring round it */
void ShadowOutlineDraw(entry *svtx, int frame_idx, void *ot, gool_object *obj) {
  svtx_frame *shadow;
  entry *model;
  tgeo_header *header;

  if (!obj->global || !obj->parent) { return; }
  if (!ShadowOutlined(game_settings.shadow_outline, NSEIDToString(obj->global->eid), CoopIsPlayer(obj->parent))) {
    return;
  }
  shadow = reinterpret_cast<svtx_frame*>(svtx->items[frame_idx]);
  model = NSLookup(&shadow->tgeo);
  if (ISERRORCODE(model)) { return; }
  header = reinterpret_cast<tgeo_header*>(model->items[0]);
  GfxTransformSvtx(Ring(shadow, header->scale_y), ot, obj);
}
