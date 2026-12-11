/*
 * the level ahead of the eye, in the game. see levelahead.h
 */
#include "levelahead.h"
#include "firstperson.h"
#include "gfx.h"
#include "formats/zdat.h"
#include "formats/wgeo.h"

extern entry *cur_zone;

/*
 * a zone made of worlds ahead, to draw them as the eye's own zone's are: all
 * that draws a zone's worlds reads them from cur_zone. its header is the
 * eye's zone's but for its worlds, so they get that zone's fog and light
 */
static uint32_t pass_zone_words[(sizeof(entry) + sizeof(uint8_t*) + 3) / 4];
static entry *pass_zone = (entry*)pass_zone_words;
static zone_header pass_header;

/* 0 unless it's in memory: looking it up would load it */
static nsd_pte *EntryInMemory(entry_ref *ref) {
  nsd_pte *pte;

  pte = ref->pte;
  if (ref->is_eid) { pte = NSProbeSafe(ref->eid); }
  if (ISERRORCODE(pte) || (pte->pgid & 1)) { return 0; }
  return pte;
}

static int TexturesInMemory(nsd_pte *world) {
  wgeo_header *header;
  uint32_t i;

  header = (wgeo_header*)world->entry->items[0];
  for (i=0;i<header->tpag_count;i++) {
    if (!EntryInMemory((entry_ref*)&header->tpags[i])) { return 0; }
  }
  return 1;
}

/* the names of a zone's worlds that can be drawn as they are; returns how many */
static int WorldsInMemory(zone_header *header, eid_t *worlds) {
  nsd_pte *world;
  uint32_t i;
  int count;

  count = 0;
  for (i=0;i<header->world_count;i++) {
    world = EntryInMemory((entry_ref*)&header->worlds[i].eid);
    if (world && TexturesInMemory(world)) { worlds[count++] = world->eid; }
  }
  return count;
}

static void ListWorldsAhead(zone_header *own, level_ahead_worlds *ahead) {
  eid_t own_worlds[LEVEL_AHEAD_PASS_WORLDS], theirs[LEVEL_AHEAD_PASS_WORLDS];
  entry *neighbor;
  uint32_t i;
  int own_count, their_count;

  ahead->count = 0;
  own_count = WorldsInMemory(own, own_worlds);
  for (i=0;i<own->neighbor_count;i++) {
    neighbor = NSLookup(&own->neighbors[i]);
    if (ISERRORCODE(neighbor)) { continue; }
    their_count = WorldsInMemory((zone_header*)neighbor->items[0], theirs);
    LevelAheadAddZone(ahead, own_worlds, own_count, theirs, their_count);
  }
}

static void DrawPass(
  zone_header *own,
  const eid_t *worlds,
  int count,
  void (*draw_zones_worlds)(void *ot),
  void *ot) {
  int i;

  pass_header = *own;
  pass_header.world_count = count;
  for (i=0;i<count;i++)
    pass_header.worlds[i].eid = worlds[i];
  GfxLoadWorlds(&pass_header); /* places them by the camera, the eye */
  pass_zone->item_count = 1;
  pass_zone->items[0] = (uint8_t*)&pass_header;
  cur_zone = pass_zone;
  draw_zones_worlds(ot);
}

void LevelAheadDraw(void (*draw_zones_worlds)(void *ot), void *ot) {
  static level_ahead_worlds ahead;
  entry *own_zone;
  zone_header *own;
  int first, count;

  if (!FirstPersonGameSeesThroughEye()) { return; }
  own_zone = cur_zone;
  own = (zone_header*)own_zone->items[0];
  ListWorldsAhead(own, &ahead);
  for (first=0;first<ahead.count;first+=LEVEL_AHEAD_PASS_WORLDS) {
    count = LevelAheadPassSize(ahead.count, first);
    DrawPass(own, &ahead.worlds[first], count, draw_zones_worlds, ot);
  }
  cur_zone = own_zone;
}
