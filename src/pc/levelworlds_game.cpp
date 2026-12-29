/*
 * the level's worlds, in the game. see levelworlds.h
 */
#include "levelworlds.h"
#include "boulder_walls.h"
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
static std::vector<boulder_world> made_worlds;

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

static level_polygon LevelPolygon(entry *world, const wgeo_polygon *polygon) {
  wgeo_header *header;
  const wgeo_vertex *vertices, *vertex;
  level_polygon read;
  int corners[3], i;

  header = WorldHeader(world);
  vertices = reinterpret_cast<wgeo_vertex*>(world->items[2]);
  corners[0] = polygon->a_idx;
  corners[1] = polygon->b_idx;
  corners[2] = polygon->c_idx;
  for (i=0;i<3;i++) {
    vertex = &vertices[corners[i]];
    read.corners[i] = SwWorldVertexPosition(vertex);
    read.corners[i].x += header->trans_x;
    read.corners[i].y += header->trans_y;
    read.corners[i].z += header->trans_z;
    read.colors[i].r = vertex->r;
    read.colors[i].g = vertex->g;
    read.colors[i].b = vertex->b;
  }
  read.texture = *reinterpret_cast<wgeo_texinfo*>(&reinterpret_cast<uint32_t*>(header->texinfos)[polygon->tinf_idx]);
  read.texture_page = EntryName(&header->tpags[polygon->tpag_idx]);
  return read;
}

static level_polygons LevelsPolygons(void) {
  const wgeo_polygon *world_polygons;
  level_polygons polygons;
  entry *world;
  uint32_t i;
  int world_idx;

  for (world_idx=0;world_idx<level.count;world_idx++) {
    world = EntryNamed(level.worlds[world_idx].name);
    if (!world || level.worlds[world_idx].is_backdrop) { continue; }
    world_polygons = reinterpret_cast<wgeo_polygon*>(world->items[1]);
    for (i=0;i<WorldHeader(world)->poly_count;i++)
      polygons.push_back(LevelPolygon(world, &world_polygons[i]));
  }
  return polygons;
}

static void MakeWorld(const level_polygons &polygons) {
  if (!polygons.empty()) { made_worlds.push_back(BoulderWorldOf(polygons)); }
}

static void MakeMissingWalls(void) {
  level_polygons polygons;

  made_worlds.clear();
  if (!LevelAheadIsBoulderLevel(ns.ldat->lid)) { return; }
  polygons = LevelsPolygons();
  for (const boulder_pit &pit : BoulderPits(ns.ldat->lid)) {
    MakeWorld(BoulderPitFarWall(&pit, polygons));
    MakeWorld(BoulderPitSides(&pit, BoulderPillars(ns.ldat->lid), polygons));
  }
  for (const boulder_pillar &pillar : BoulderPillars(ns.ldat->lid))
    MakeWorld(BoulderPillarBack(&pillar, polygons));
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
  MakeMissingWalls();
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

static void SetPassWorlds(const eid_t *worlds, int count) {
  int i;

  pass_header.world_count = count;
  for (i=0;i<count;i++)
    pass_header.worlds[i].eid = worlds[i];
  GfxLoadWorlds(&pass_header); /* places them by the camera, the eye */
}

static void SetPassMadeWorlds(boulder_world *worlds, int count) {
  zone_world *placed;
  int i;

  pass_header.world_count = count;
  for (i=0;i<count;i++) {
    placed = &pass_header.worlds[i];
    placed->polygons = worlds[i].polygons.data();
    placed->vertices = worlds[i].vertices.data();
    GfxPlaceWorld(placed, BoulderWorldHeader(&worlds[i]));
  }
}

/*
 * from the last world to the first, as each pass goes through its own: polygons
 * far off share a place in the draw order, where they go in the order they're
 * added, which mustn't change with how the worlds in view fall into passes
 */
static void DrawInPasses(const level_ahead_list *worlds, void *ot) {
  int pass;

  for (pass=LevelWorldsPassCount(worlds->count)-1;pass>=0;pass--) {
    SetPassWorlds(&worlds->names[pass*LEVEL_WORLDS_PASS_MAX], LevelWorldsPassSize(worlds->count, pass));
    GfxTransformCurZoneWorlds(ot);
  }
}

static void DrawMadeInPasses(void *ot) {
  int pass, count;

  count = made_worlds.size();
  for (pass=LevelWorldsPassCount(count)-1;pass>=0;pass--) {
    SetPassMadeWorlds(&made_worlds[pass*LEVEL_WORLDS_PASS_MAX], LevelWorldsPassSize(count, pass));
    GfxTransformCurZoneWorlds(ot);
  }
}

static void DrawThroughPassZone(const level_ahead_list *worlds, void *ot) {
  entry *own_zone;

  own_zone = cur_zone;
  pass_header = *ZoneHeader(own_zone);
  pass_zone->item_count = 1;
  pass_zone->items[0] = reinterpret_cast<uint8_t*>(&pass_header);
  cur_zone = pass_zone;
  DrawMadeInPasses(ot);
  DrawInPasses(worlds, ot);
  cur_zone = own_zone;
}

static void DrawRestOfLevel(void *ot) {
  level_worlds_here here;
  level_worlds_chosen chosen;

  if (!level_is_listed) { ListLevelsWorlds(); }
  params.depth_max = LevelWorldsDepthMax(&params.zone_mist);
  here = WorldsHere(ZoneHeader(cur_zone));
  LevelWorldsChoose(&level, &here, IsInView, &chosen);
  DrawThroughPassZone(&chosen.names, ot);
  if (!chosen.some_left_out) { terrain_reach = max(terrain_reach, params.depth_max); }
  params.depth_max = INT32_MAX;
}

void LevelWorldsDraw(void *ot) {
  if (!FirstPersonGameManuallyControlledCamera()) { return; }
  NSLoadOnlyToDraw(1);
  DrawRestOfLevel(ot);
  NSLoadOnlyToDraw(0);
}
