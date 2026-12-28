/*
 * the level ahead of the eye, in the game. see levelahead.h
 */
#include <cmath>
#include "levelahead.h"
#include "firstperson.h"
#include "gfx.h"
#include "level.h"
#include "formats/zdat.h"
#include "formats/wgeo.h"
#include "gfx/gl.h"
#include "gfx/pcgfx.h"
#include "gfx/picturecull.h"
#include "gfx/soft.h"
#include "reach.h"

extern ns_struct ns;
extern entry *cur_zone;
extern mat16 ms_cam_rot;
extern sw_transform_struct params;

/* the rest is for the objects, and for polygons the near plane cuts in two */
STATIC_CHECK(LEVEL_AHEAD_POLYGONS_MAX * sizeof(poly3i) <= GL_PRIMS_SIZE / 4 * 3, "the level's polygons fit");

/*
 * a zone made of worlds ahead, to draw them as the eye's own zone's are: all
 * that draws a zone's worlds reads them from cur_zone. its header is the
 * eye's zone's but for its worlds, so they get that zone's fog and light
 */
static uint32_t pass_zone_words[(sizeof(entry) + sizeof(uint8_t*) + 3) / 4];
static entry *pass_zone = (entry*)pass_zone_words;
static zone_header pass_header;

/* 0 unless the game has loaded it itself: looking it up would load it */
static nsd_pte *EntryInMemory(void *en_ref) {
  entry_ref *ref;
  nsd_pte *pte;

  ref = (entry_ref*)en_ref;
  pte = ref->pte;
  if (ref->is_eid) { pte = NSProbeSafe(ref->eid); }
  if (ISERRORCODE(pte) || !NSLoadedByGame(pte)) { return 0; }
  return pte;
}

static eid_t EntryName(void *en_ref) {
  entry_ref *ref;

  ref = (entry_ref*)en_ref;
  if (ref->is_eid) { return ref->eid; }
  return ref->pte->eid;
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

/* the worlds drawn as well as the eye's own zone's, and how many polygons they come to with those */
typedef struct {
  level_ahead_list own;
  level_ahead_list ahead;
  uint32_t polygons;
  int some_left_out; /* for want of room */
} worlds_drawn;

/* round each world, from its own place; worked out once a level, as it takes every vertex */
static struct {
  eid_t world;
  picture_sphere sphere;
} world_spheres[LEVEL_AHEAD_NAMES_MAX];
static int world_sphere_count;

/* the ripple moves vertices up and down, and a shake the whole picture */
#define WORLD_SPHERE_MARGIN 1000

static picture_sphere SphereRound(const wgeo_header *header, const wgeo_vertex *vertices) {
  picture_sphere sphere;
  vec low, high, at;
  double size_squared;
  uint32_t i;
  int axis;

  low = high = SwWorldVertexPosition(&vertices[0]);
  for (i=1;i<header->vert_count;i++) {
    at = SwWorldVertexPosition(&vertices[i]);
    for (axis=0;axis<3;axis++) {
      low.c[axis] = min(low.c[axis], at.c[axis]);
      high.c[axis] = max(high.c[axis], at.c[axis]);
    }
  }
  size_squared = 0;
  for (axis=0;axis<3;axis++) {
    sphere.middle.c[axis] = (low.c[axis] + high.c[axis]) / 2;
    size_squared += (double)(high.c[axis] - low.c[axis]) * (high.c[axis] - low.c[axis]);
  }
  sphere.radius = (int32_t)(std::sqrt(size_squared) / 2) + WORLD_SPHERE_MARGIN;
  return sphere;
}

static picture_sphere WorldSphere(entry *world) {
  picture_sphere sphere;
  int i;

  for (i=0;i<world_sphere_count;i++) {
    if (world_spheres[i].world == world->eid) { return world_spheres[i].sphere; }
  }
  sphere = SphereRound((wgeo_header*)world->items[0], (wgeo_vertex*)world->items[2]);
  if (world_sphere_count < LEVEL_AHEAD_NAMES_MAX) {
    world_spheres[world_sphere_count].world = world->eid;
    world_spheres[world_sphere_count++].sphere = sphere;
  }
  return sphere;
}

void LevelAheadForgetLevel(void) {
  world_sphere_count = 0;
}

static int WorldCanShow(entry *world) {
  wgeo_header *header;
  picture_sphere sphere;
  picture_half half;
  vec from_eye;

  header = (wgeo_header*)world->items[0];
  if (header->is_backdrop) { return 1; }
  sphere = WorldSphere(world);
  from_eye.x = header->trans_x + sphere.middle.x - (cam.trans.x >> 8);
  from_eye.y = header->trans_y + sphere.middle.y - (cam.trans.y >> 8);
  from_eye.z = header->trans_z + sphere.middle.z - (cam.trans.z >> 8);
  GfxTransform(&from_eye, &ms_cam_rot, &sphere.middle);
  if (!LevelAheadReaches(sphere.middle.z, sphere.radius)) { return 0; }
  half.x = params.picture_columns / 2;
  half.y = PICTURE_CULL_ROWS / 2;
  return !PictureMissesSphere(&sphere, &half, params.screen_proj);
}

/* 0 if the level hasn't got it */
static entry *WorldNamed(eid_t name) {
  entry *world;

  world = NSLookup(&name);
  if (ISERRORCODE(world)) { return 0; }
  return world;
}

static wgeo_header *WorldHeader(entry *world) {
  return (wgeo_header*)world->items[0];
}

static void ListOwnWorlds(worlds_drawn *drawn, zone_header *own_zone) {
  entry *world;
  uint32_t i;

  for (i=0;i<own_zone->world_count;i++) {
    world = WorldNamed(EntryName(&own_zone->worlds[i].eid));
    if (!world) { continue; }
    LevelAheadAddNew(&drawn->own, 0, 0, &world->eid, 1);
    drawn->polygons += WorldHeader(world)->poly_count;
  }
}

static int IsListed(const worlds_drawn *drawn, eid_t name) {
  return LevelAheadHasName(drawn->own.names, drawn->own.count, name)
    || LevelAheadHasName(drawn->ahead.names, drawn->ahead.count, name);
}

static void AddWorldAhead(worlds_drawn *drawn, eid_t name, int zone_is_near) {
  entry *world;
  uint32_t polygons;

  if (IsListed(drawn, name)) { return; }
  world = WorldNamed(name);
  if (!world || !LevelAheadShowsWorld(zone_is_near, WorldHeader(world)->is_backdrop)) { return; }
  if (!WorldCanShow(world)) { return; }
  polygons = WorldHeader(world)->poly_count;
  if (!LevelAheadWorldFits(drawn->polygons, polygons)) {
    drawn->some_left_out = 1;
    return;
  }
  LevelAheadAddNew(&drawn->ahead, 0, 0, &name, 1);
  drawn->polygons += polygons;
}

static void AddZonesWorldsAhead(worlds_drawn *drawn, entry *zone, int zone_is_near) {
  zone_header *header;
  uint32_t i;

  header = (zone_header*)zone->items[0];
  for (i=0;i<header->world_count;i++)
    AddWorldAhead(drawn, EntryName(&header->worlds[i].eid), zone_is_near);
}

static void AddNearZonesWorlds(worlds_drawn *drawn, entry *own_zone) {
  level_ahead_list zones;
  int i;

  ListZonesWithin(own_zone, LEVEL_AHEAD_GAMES_OWN_STEPS, &zones);
  for (i=0;i<zones.count;i++)
    AddZonesWorldsAhead(drawn, EntryNamedInMemory(zones.names[i]), 1);
}

/* found by the level's own list of what's in it: some levels' zones list only the zones ahead of them as neighbours */
static void AddRestOfLevelsWorlds(worlds_drawn *drawn) {
  nsd_pte *zone;
  eid_t name;
  size_t i;

  for (i=0;i<ns.nsd_ptr->page_table_size;i++) {
    zone = &ns.page_table[i];
    if (NSEIDType(zone) != ZONE_ENTRY_TYPE) { continue; }
    name = zone->eid;
    AddZonesWorldsAhead(drawn, NSLookup(&name), 0);
  }
}

/* the near ones first, as they're the ones to keep if they don't all fit */
static void ListWorldsAhead(entry *own_zone, worlds_drawn *drawn) {
  drawn->own.count = 0;
  drawn->ahead.count = 0;
  drawn->polygons = 0;
  drawn->some_left_out = 0;
  ListOwnWorlds(drawn, (zone_header*)own_zone->items[0]);
  AddNearZonesWorlds(drawn, own_zone);
  AddRestOfLevelsWorlds(drawn);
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
  worlds_drawn drawn;
  entry *own_zone;

  if (!FirstPersonGameManuallyControlledCamera()) { return; }
  own_zone = cur_zone;
  NSLoadOnlyToDraw(1);
  ListWorldsAhead(own_zone, &drawn);
  pass_zone->item_count = 1;
  pass_zone->items[0] = (uint8_t*)&pass_header;
  cur_zone = pass_zone;
  DrawAhead((zone_header*)own_zone->items[0], &drawn.ahead, ot);
  cur_zone = own_zone;
  NSLoadOnlyToDraw(0);
  if (!drawn.some_left_out) { terrain_reach = REACH_UNKNOWN; } /* no object is past the end of what's drawn */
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