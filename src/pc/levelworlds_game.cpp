/*
 * the level's worlds, in the game. see levelworlds.h
 */
#include "levelworlds.h"
#include "firstperson.h"
#include "gfx.h"
#include "formats/zdat.h"
#include "formats/wgeo.h"
#include "gfx/gl.h"
#include "gfx/pcgfx.h"
#include "gfx/soft.h"
#include "reach.h"

extern ns_struct ns;
extern entry *cur_zone;
extern mat16 ms_cam_rot;
extern sw_transform_struct params;

/* a frame between game frames goes after the game frame's own (GLDrawTweenFrame) */
#define FRAMES_IN_PRIMS 2
/* the rest is for the objects, and for polygons the near plane cuts in two */
STATIC_CHECK(
  FRAMES_IN_PRIMS * LEVEL_WORLDS_POLYGONS_MAX * sizeof(poly3i) <= GL_PRIMS_SIZE / 4 * 3,
  "the level's polygons fit");

/* world units: room for the ripple, and for a small shake of the screen */
#define WORLD_RADIUS_MARGIN 1000

/*
 * a zone made of some of the worlds, to draw them as the eye's own zone's are:
 * all that draws a zone's worlds reads them from cur_zone. its header is the
 * eye's zone's but for its worlds, so they get that zone's fog and light
 */
static uint32_t pass_zone_words[(sizeof(entry) + sizeof(uint8_t*) + 3) / 4];
static entry *pass_zone = reinterpret_cast<entry*>(pass_zone_words);
static zone_header pass_header;

static level_worlds level;
static int level_is_listed;

static zone_header *ZoneHeader(entry *zone) {
  return reinterpret_cast<zone_header*>(zone->items[0]);
}

static wgeo_header *WorldHeader(entry *world) {
  return reinterpret_cast<wgeo_header*>(world->items[0]);
}

/* looking up a zone's reference to an entry (GfxLoadWorlds) puts its place in the page table there */
static eid_t EntryName(eid_t *zones_reference) {
  entry_ref *ref;

  ref = reinterpret_cast<entry_ref*>(zones_reference);
  if (ref->is_eid) { return ref->eid; }
  return ref->pte->eid;
}

/* name is a copy: looking it up writes over it */
static entry *EntryNamed(eid_t name) {
  entry *named;

  named = NSLookup(&name);
  if (ISERRORCODE(named)) { return 0; }
  return named;
}

static level_box WorldBox(entry *world) {
  const wgeo_vertex *vertices;
  level_box box;
  vec at;
  uint32_t i;

  vertices = reinterpret_cast<wgeo_vertex*>(world->items[2]);
  box.low = box.high = SwWorldVertexPosition(&vertices[0]);
  for (i=1;i<WorldHeader(world)->vert_count;i++) {
    at = SwWorldVertexPosition(&vertices[i]);
    LevelBoxTakeIn(&box, &at);
  }
  return box;
}

static level_world LevelWorld(entry *world) {
  wgeo_header *header;
  level_world listed;
  level_box box;

  header = WorldHeader(world);
  box = WorldBox(world);
  listed.name = world->eid;
  listed.polygon_count = header->poly_count;
  listed.is_backdrop = header->is_backdrop;
  listed.middle.x = header->trans_x + (box.low.x + box.high.x) / 2;
  listed.middle.y = header->trans_y + (box.low.y + box.high.y) / 2;
  listed.middle.z = header->trans_z + (box.low.z + box.high.z) / 2;
  listed.radius = LevelBoxRadius(&box) + WORLD_RADIUS_MARGIN;
  return listed;
}

static void ListZonesWorlds(entry *zone) {
  zone_header *header;
  level_world listed;
  entry *world;
  uint32_t i;

  header = ZoneHeader(zone);
  for (i=0;i<header->world_count;i++) {
    world = EntryNamed(EntryName(&header->worlds[i].eid));
    if (!world) { continue; }
    listed = LevelWorld(world);
    LevelWorldsAdd(&level, &listed);
  }
}

/* zones aren't found by their neighbours: some levels' list only the ones ahead of them */
static void ListLevelsWorlds(void) {
  entry *zone;
  size_t i;

  level.count = 0;
  level.some_left_out = 0;
  for (i=0;i<ns.nsd_ptr->page_table_size;i++) {
    if (NSEIDType(&ns.page_table[i]) != ZONE_ENTRY_TYPE) { continue; }
    zone = EntryNamed(ns.page_table[i].eid);
    if (zone) { ListZonesWorlds(zone); }
  }
  level_is_listed = 1;
}

void LevelWorldsForgetLevel(void) {
  level_is_listed = 0;
}

static void NameZonesWorlds(zone_header *zone, level_ahead_list *names) {
  uint32_t i;

  for (i=0;i<zone->world_count;i++)
    LevelAheadAddName(names, EntryName(&zone->worlds[i].eid));
}

static uint32_t PolygonsOf(const level_ahead_list *worlds) {
  entry *world;
  uint32_t polygons;
  int i;

  polygons = 0;
  for (i=0;i<worlds->count;i++) {
    world = EntryNamed(worlds->names[i]);
    if (world) { polygons += WorldHeader(world)->poly_count; }
  }
  return polygons;
}

static level_worlds_here WorldsHere(zone_header *own_zone) {
  level_worlds_here here;
  entry *neighbor;
  uint32_t i;

  here.own.count = 0;
  here.near.count = 0;
  NameZonesWorlds(own_zone, &here.own);
  here.own_polygons = PolygonsOf(&here.own);
  for (i=0;i<own_zone->neighbor_count;i++) {
    neighbor = EntryNamed(EntryName(&own_zone->neighbors[i]));
    if (neighbor) { NameZonesWorlds(ZoneHeader(neighbor), &here.near); }
  }
  return here;
}

static picture_sphere SphereFromEye(const level_world *world) {
  picture_sphere sphere;
  vec from_eye;

  from_eye.x = world->middle.x - (cam.trans.x >> 8);
  from_eye.y = world->middle.y - (cam.trans.y >> 8);
  from_eye.z = world->middle.z - (cam.trans.z >> 8);
  GfxTransform(&from_eye, &ms_cam_rot, &sphere.middle);
  sphere.radius = world->radius;
  return sphere;
}

static int IsInView(const level_world *world) {
  picture_sphere sphere;
  picture_half half;

  if (world->is_backdrop) { return 1; }
  sphere = SphereFromEye(world);
  if (!LevelWorldIsNearEnough(sphere.middle.z, sphere.radius, params.depth_max)) { return 0; }
  half = PictureHalf(params.picture_columns);
  return !PictureMissesSphere(&sphere, &half, params.screen_proj);
}

static int32_t DepthMax(void) {
  int32_t fog_complete_depth;

  fog_complete_depth = GfxFogCompleteDepth();
  return LevelWorldsDepthMax(fog_complete_depth != 0, &params.far_color, fog_complete_depth);
}

static void SetPassWorlds(const eid_t *worlds, int count) {
  int i;

  pass_header.world_count = count;
  for (i=0;i<count;i++)
    pass_header.worlds[i].eid = worlds[i];
  GfxLoadWorlds(&pass_header); /* places them by the camera, the eye */
}

/*
 * from the last world to the first, as each pass goes through its own: polygons
 * far off share a place in the draw order, where they go in the order they're
 * added, which mustn't change with how the worlds in view fall into passes
 */
static void DrawInPasses(entry *own_zone, const level_ahead_list *worlds, void *ot) {
  int pass;

  pass_header = *ZoneHeader(own_zone);
  pass_zone->item_count = 1;
  pass_zone->items[0] = reinterpret_cast<uint8_t*>(&pass_header);
  cur_zone = pass_zone;
  for (pass=LevelWorldsPassCount(worlds->count)-1;pass>=0;pass--) {
    SetPassWorlds(&worlds->names[pass*LEVEL_WORLDS_PASS_MAX], LevelWorldsPassSize(worlds->count, pass));
    GfxTransformCurZoneWorlds(ot);
  }
  cur_zone = own_zone;
}

static void DrawRestOfLevel(void *ot) {
  level_worlds_here here;
  level_worlds_chosen chosen;

  if (!level_is_listed) { ListLevelsWorlds(); }
  params.depth_max = DepthMax();
  here = WorldsHere(ZoneHeader(cur_zone));
  LevelWorldsChoose(&level, &here, IsInView, &chosen);
  DrawInPasses(cur_zone, &chosen.names, ot);
  if (!chosen.some_left_out) { terrain_reach = max(terrain_reach, params.depth_max); }
  params.depth_max = INT32_MAX;
}

void LevelWorldsDraw(void *ot) {
  if (!FirstPersonGameManuallyControlledCamera()) { return; }
  NSLoadOnlyToDraw(1);
  DrawRestOfLevel(ot);
  NSLoadOnlyToDraw(0);
}
