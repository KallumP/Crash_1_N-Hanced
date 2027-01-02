/*
 * the objects of the level ahead of the eye, in the game. see levelahead.h
 */
#include "levelahead.h"
#include "firstperson.h"
#include "level.h"
#include "formats/zdat.h"

extern ns_struct ns;
extern entry *cur_zone;

/* 0 unless the game has loaded it itself: looking it up would load it */
static nsd_pte *EntryLoadedByGame(void *en_ref) {
  entry_ref *ref;
  nsd_pte *pte;

  ref = (entry_ref*)en_ref;
  pte = ref->pte;
  if (ref->is_eid) { pte = NSProbeSafe(ref->eid); }
  if (ISERRORCODE(pte) || !NSLoadedByGame(pte)) { return 0; }
  return pte;
}

static entry *EntryNamedLoadedByGame(eid_t name) {
  entry_ref ref;
  nsd_pte *pte;

  ref.eid = name;
  pte = EntryLoadedByGame(&ref);
  if (!pte) { return 0; }
  return pte->entry_ptr;
}

static int ListNeighborsLoadedByGame(zone_header *header, eid_t *names) {
  nsd_pte *neighbor;
  uint32_t i;
  int count;

  count = 0;
  for (i=0;i<header->neighbor_count;i++) {
    neighbor = EntryLoadedByGame(&header->neighbors[i]);
    if (neighbor) { names[count++] = neighbor->eid; }
  }
  return count;
}

static int ListNeighborsLoadedByGameOf(eid_t name, eid_t *names) {
  entry *zone;

  zone = EntryNamedLoadedByGame(name);
  if (!zone) { return 0; }
  return ListNeighborsLoadedByGame((zone_header*)zone->items[0], names);
}

static void ListZonesWithin(entry *zone, int steps, level_ahead_list *zones) {
  LevelAheadListWithin(zones, zone->eid, steps, ListNeighborsLoadedByGameOf);
}

void LevelAheadListZonesWithObjects(level_ahead_list *zones) {
  ListZonesWithin(cur_zone, LevelAheadObjectSteps(FirstPersonGameApplies(), ns.ldat->lid), zones);
}

/* the zones further off than the game's own whose objects were made */
static level_ahead_list made_for;

static void EndZoneObjects(eid_t name) {
  entry *zone;

  zone = EntryNamedLoadedByGame(name);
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
  int i;

  if (!cur_zone) { return; }
  ListZonesWithin(cur_zone, LEVEL_AHEAD_GAMES_OWN_STEPS, &near);
  LevelAheadListZonesWithObjects(&reach);
  far.count = 0;
  LevelAheadAddNew(&far, near.names, near.count, reach.names, reach.count);
  EndObjectsLeftBehind(&far, &near);
  for (i=0;i<far.count;i++)
    LevelSpawnZoneObjects(EntryNamedLoadedByGame(far.names[i]));
  made_for = far;
}