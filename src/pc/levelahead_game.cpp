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
static nsd_pte *EntryInMemory(void *en_ref) {
  entry_ref *ref;
  nsd_pte *pte;

  ref = (entry_ref*)en_ref;
  pte = ref->pte;
  if (ref->is_eid) { pte = NSProbeSafe(ref->eid); }
  if (ISERRORCODE(pte) || (pte->pgid & 1)) { return 0; }
  return pte;
}

static int TexturesInMemory(nsd_pte *world) {
  wgeo_header *header;
  uint32_t i;

  header = (wgeo_header*)world->entry_ptr->items[0];
  for (i=0;i<header->tpag_count;i++) {
    if (!EntryInMemory(&header->tpags[i])) { return 0; }
  }
  return 1;
}

static eid_t EntryName(void *en_ref) {
  entry_ref *ref;

  ref = (entry_ref*)en_ref;
  if (ref->is_eid) { return ref->eid; }
  return ref->pte->eid;
}

static int WorldInMemory(void *world_ref) {
  nsd_pte *world;

  world = EntryInMemory(world_ref);
  return world && TexturesInMemory(world);
}

/* the names of a zone's worlds that are drawn (LevelAheadWorldIsDrawn); returns how many */
static int ListWorldsDrawn(zone_header *header, eid_t *worlds) {
  uint32_t i;
  int count, custom_level, in_memory;

  count = 0;
  custom_level = ns.ldat->lid == LID_TEST;
  for (i=0;i<header->world_count;i++) {
    in_memory = WorldInMemory(&header->worlds[i].eid);
    if (!LevelAheadWorldIsDrawn(custom_level, in_memory)) { continue; }
    worlds[count++] = EntryName(&header->worlds[i].eid);
  }
  return count;
}

static entry *EntryNamedInMemory(eid_t name) {
  entry_ref ref;
  nsd_pte *pte;

  ref.eid = name;
  pte = EntryInMemory(&ref);
  if (!pte) { return 0; }
  return pte->entry_ptr;
}

/* the names of a zone's neighbours that are in memory; returns how many */
static int ListNeighborsInMemory(zone_header *header, eid_t *names) {
  nsd_pte *neighbor;
  uint32_t i;
  int count;

  count = 0;
  for (i=0;i<header->neighbor_count;i++) {
    neighbor = EntryInMemory(&header->neighbors[i]);
    if (neighbor) { names[count++] = neighbor->eid; }
  }
  return count;
}

static int ListNeighborsInMemoryOf(eid_t name, eid_t *names) {
  entry *zone;

  zone = EntryNamedInMemory(name);
  return ListNeighborsInMemory((zone_header*)zone->items[0], names);
}

/* only those in memory */
static void ListZonesWithin(entry *zone, int steps, level_ahead_list *zones) {
  LevelAheadListWithin(zones, zone->eid, steps, ListNeighborsInMemoryOf);
}

static void ListWorldsAhead(entry *own_zone, level_ahead_list *ahead) {
  level_ahead_list zones;
  eid_t own_worlds[LEVEL_AHEAD_PASS_WORLDS], theirs[LEVEL_AHEAD_PASS_WORLDS];
  entry *zone;
  int i, own_count, their_count;

  ahead->count = 0;
  own_count = ListWorldsDrawn((zone_header*)own_zone->items[0], own_worlds);
  ListZonesWithin(own_zone, LevelAheadWorldSteps(ns.ldat->lid), &zones);
  for (i=0;i<zones.count;i++) {
    zone = EntryNamedInMemory(zones.names[i]);
    their_count = ListWorldsDrawn((zone_header*)zone->items[0], theirs);
    LevelAheadAddNew(ahead, own_worlds, own_count, theirs, their_count);
  }
}

static void SetPassWorlds(zone_header *own, const eid_t *worlds, int count) {
  int i;

  pass_header = *own;
  pass_header.world_count = count;
  for (i=0;i<count;i++)
    pass_header.worlds[i].eid = worlds[i];
  GfxLoadWorlds(&pass_header); /* places them by the camera, the eye */
}

static void DrawAhead(zone_header *own, const level_ahead_list *ahead, void *ot) {
  int first, count;

  for (first=0;first<ahead->count;first+=LEVEL_AHEAD_PASS_WORLDS) {
    count = LevelAheadPassSize(ahead->count, first);
    SetPassWorlds(own, &ahead->names[first], count);
    GfxTransformCurZoneWorlds(ot);
  }
}

void LevelAheadDraw(void *ot) {
  level_ahead_list ahead;
  entry *own_zone;

  if (!FirstPersonGameManuallyControlledCamera()) { return; }
  own_zone = cur_zone;
  ListWorldsAhead(own_zone, &ahead);
  pass_zone->item_count = 1;
  pass_zone->items[0] = (uint8_t*)&pass_header;
  cur_zone = pass_zone;
  DrawAhead((zone_header*)own_zone->items[0], &ahead, ot);
  cur_zone = own_zone;
}

/* the zones further off than the game's own whose objects were made */
static level_ahead_list made_for;

static void EndZoneObjects(eid_t name) {
  entry *zone;

  zone = EntryNamedInMemory(name);
  if (zone) { GoolZoneObjectsTerminate(zone); }
}

static void EndObjectsLeftBehind(
  const level_ahead_list *far,
  const level_ahead_list *near) {
  level_ahead_list left;
  int i;

  LevelAheadListLeftBehind(&left, &made_for, far, near);
  for (i=0;i<left.count;i++)
    EndZoneObjects(left.names[i]);
}

void LevelAheadEndObjects(void) {
  int i;

  for (i=0;i<made_for.count;i++)
    EndZoneObjects(made_for.names[i]);
  made_for.count = 0;
}

void LevelAheadMakeObjects(void) {
  level_ahead_list near, reach, far;
  int i, steps;

  if (!cur_zone) { return; }
  steps = LevelAheadObjectSteps(FirstPersonGameApplies(), ns.ldat->lid);
  ListZonesWithin(cur_zone, LEVEL_AHEAD_GAMES_OWN_STEPS, &near);
  ListZonesWithin(cur_zone, steps, &reach);
  far.count = 0;
  LevelAheadAddNew(&far, near.names, near.count, reach.names, reach.count);
  EndObjectsLeftBehind(&far, &near);
  for (i=0;i<far.count;i++)
    LevelSpawnZoneObjects(EntryNamedInMemory(far.names[i]));
  made_for = far;
}