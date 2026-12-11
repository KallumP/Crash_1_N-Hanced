/*
 * the level ahead of the eye, in the game. see levelahead.h
 */
#include "levelahead.h"
#include "firstperson.h"
#include "gfx.h"
#include "level.h"
#include "formats/zdat.h"
#include "formats/wgeo.h"

extern ns_struct ns;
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

static entry *EntryNamedInMemory(eid_t name) {
  entry_ref ref;
  nsd_pte *pte;

  ref.eid = name;
  pte = EntryInMemory(&ref);
  if (!pte) { return 0; }
  return pte->entry;
}

#define ZONE_NEIGHBORS_MAX 8

/* the names of a zone's neighbours that are in memory; returns how many */
static int NeighborsInMemory(zone_header *header, eid_t *names) {
  nsd_pte *neighbor;
  uint32_t i;
  int count;

  count = 0;
  for (i=0;i<header->neighbor_count;i++) {
    neighbor = EntryInMemory((entry_ref*)&header->neighbors[i]);
    if (neighbor) { names[count++] = neighbor->eid; }
  }
  return count;
}

static void AddNeighborsOf(eid_t name, level_ahead_list *zones) {
  eid_t theirs[ZONE_NEIGHBORS_MAX];
  entry *zone;
  int their_count;

  zone = EntryNamedInMemory(name);
  their_count = NeighborsInMemory((zone_header*)zone->items[0], theirs);
  LevelAheadAddNew(zones, 0, 0, theirs, their_count);
}

/* the zones in memory within that many steps of this one, itself first, each once */
static void ListZonesWithin(entry *zone, int steps, level_ahead_list *zones) {
  int step, i, reached;

  zones->names[0] = zone->eid;
  zones->count = 1;
  for (step=0;step<steps;step++) {
    reached = zones->count;
    for (i=0;i<reached;i++)
      AddNeighborsOf(zones->names[i], zones);
  }
}

static void ListWorldsAhead(entry *own_zone, level_ahead_list *ahead) {
  static level_ahead_list zones;
  eid_t own_worlds[LEVEL_AHEAD_PASS_WORLDS], theirs[LEVEL_AHEAD_PASS_WORLDS];
  entry *zone;
  int i, own_count, their_count;

  ahead->count = 0;
  own_count = WorldsInMemory((zone_header*)own_zone->items[0], own_worlds);
  ListZonesWithin(own_zone, LevelAheadWorldSteps(ns.ldat->lid), &zones);
  for (i=0;i<zones.count;i++) {
    zone = EntryNamedInMemory(zones.names[i]);
    their_count = WorldsInMemory((zone_header*)zone->items[0], theirs);
    LevelAheadAddNew(ahead, own_worlds, own_count, theirs, their_count);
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
  static level_ahead_list ahead;
  entry *own_zone;
  zone_header *own;
  int first, count;

  if (!FirstPersonGameSeesThroughEye()) { return; }
  own_zone = cur_zone;
  own = (zone_header*)own_zone->items[0];
  ListWorldsAhead(own_zone, &ahead);
  for (first=0;first<ahead.count;first+=LEVEL_AHEAD_PASS_WORLDS) {
    count = LevelAheadPassSize(ahead.count, first);
    DrawPass(own, &ahead.names[first], count, draw_zones_worlds, ot);
  }
  cur_zone = own_zone;
}

/* the zones further off than the game's own whose objects were made */
static level_ahead_list made_for;

static void EndZonesObjects(eid_t name) {
  entry *zone;

  zone = EntryNamedInMemory(name);
  if (zone) { GoolZoneObjectsTerminate(zone); }
}

/* a zone that's a neighbour now is the game's own: it ends that zone's objects itself */
static void EndObjectsLeftBehind(const level_ahead_list *far, const eid_t *near, int near_count) {
  eid_t name;
  int i;

  for (i=0;i<made_for.count;i++) {
    name = made_for.names[i];
    if (LevelAheadHasName(far->names, far->count, name)) { continue; }
    if (LevelAheadHasName(near, near_count, name)) { continue; }
    EndZonesObjects(name);
  }
}

void LevelAheadEndObjects(void) {
  int i;

  for (i=0;i<made_for.count;i++)
    EndZonesObjects(made_for.names[i]);
  made_for.count = 0;
}

#define NEXT_ZONES 1 /* steps to the zones whose objects the game makes itself */

void LevelAheadMakeObjects(void) {
  static level_ahead_list near, reach, far;
  int i, steps;

  if (!cur_zone) { return; }
  steps = LevelAheadObjectSteps(FirstPersonGameIsOn(), ns.ldat->lid);
  ListZonesWithin(cur_zone, NEXT_ZONES, &near);
  ListZonesWithin(cur_zone, steps, &reach);
  far.count = 0;
  LevelAheadAddNew(&far, near.names, near.count, reach.names, reach.count);
  EndObjectsLeftBehind(&far, near.names, near.count);
  for (i=0;i<far.count;i++)
    LevelSpawnZoneObjects(EntryNamedInMemory(far.names[i]));
  made_for = far;
}