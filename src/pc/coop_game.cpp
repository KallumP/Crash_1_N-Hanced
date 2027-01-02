/*
 * coop in the game: what it has to ask the loaded level. see coop.h
 */
#include "coop.h"
#include "mapfollow.h"
#include "titlestate.h"
#include "level.h"
#include "solid.h"
#include "ns.h"
#include "settings.h"
#include "globals.h"

#define NO_FLOOR       -999999999 /* the game's own floor search's "nothing there" */
#define FLOOR_BELOW    0x8000     /* how far under a spot still counts as its floor: a third of a box */
#define FLOOR_ABOVE    62500      /* and how far over it: the step up the game lets crash land on */

extern ns_struct ns;
extern entry *cur_zone;
extern pad pads[2];
extern bound test_bound_surface; /* the sliver of crash the game finds his floor with */

static zone_query floor_query;

/* pits, water and the like aren't floor to start on */
static int SkipHazardNode(gool_object *obj, uint32_t node) {
  return 1;
}

/* whether there's level floor at a place, and its height: boxes and platforms don't count */
int CoopFloorAt(const vec *place, int32_t *floor_height) {
  zone_query_summary found;
  vec at;
  bound feet;

  if (!cur_zone) { return 0; }
  at = *place;
  ZoneQueryOctrees(&at, 0, &floor_query);
  GoolCalcBound(&test_bound_surface, &at, &feet);
  feet.p1.y -= FLOOR_BELOW;
  FindFloorY(0, &floor_query, &floor_query.nodes_bound, &feet, at.y + FLOOR_ABOVE,
    &found, NO_FLOOR, SkipHazardNode);
  if (found.floor_nodes_y == NO_FLOOR && found.solid_nodes_y == NO_FLOOR) { return 0; }
  *floor_height = found.floor_nodes_y != NO_FLOOR ? found.floor_nodes_y : found.solid_nodes_y;
  return 1;
}

int CoopFloorBelow(vec *trans) {
  int32_t floor_height;

  return CoopFloorAt(trans, &floor_height);
}

#define TWO_BOXES_LEFT { -0x32000, 0, 0 }
#define ONE_BOX_LEFT   { -0x19000, 0, 0 } /* where two boxes left is a pit or a ledge */
#define ON_PLAYER_ONE  { 0, 0, 0 }        /* where there is no room beside him */
#define ONE_BOX_RIGHT  { 0x19000, 0, 0 }
#define ONE_AND_A_HALF_BOXES_RIGHT { 0x25800, 0, 0 } /* where two boxes right is a pit or a ledge */
#define TWO_BOXES_RIGHT_ONE_NEARER { 0x32000, 0, 0x19000 } /* two boxes right, a box towards the camera */
#define ONE_AND_A_HALF_BOXES_AWAY  { 0, 0, -0x25800 } /* away from the camera */

/* the base levels' spawns where two boxes right of player one is a wall or the like */
static const coop_spawn_spot base_spawn_spots[] = {
  { LID_JUNGLEROLLERS, { -615168, 2236928, 15666176 }, ONE_BOX_LEFT },   /* checkpoint 46 */
  { LID_BOULDERS,      { 2303744, 9011200, -23501312 }, ONE_BOX_LEFT },   /* start */
  { LID_BOULDERS,      { 2303232, 6860544, -5172480 }, ONE_BOX_LEFT },    /* checkpoint 59 */
  { LID_BOULDERDASH,   { 2252032, 6861568, -5223168 }, ONE_BOX_LEFT },    /* checkpoint 79 */
  { LID_BOULDERDASH,   { 2099200, 8293888, -17664768 }, ONE_AND_A_HALF_BOXES_RIGHT }, /* start */
  { LID_CORTEXPOWER,   { 3276032, 1075200, 22527232 }, ONE_BOX_LEFT },    /* checkpoint 84 */
  { LID_LIGHTSOUT,     { 2048000, 1024000, 31948800 }, ONE_BOX_LEFT },   /* start */
  { LID_DRNBRIO,       { 204800, -256, -205568 }, TWO_BOXES_LEFT },        /* start */
  { LID_THELAB,        { 2048000, 1024000, 31948800 }, ONE_BOX_LEFT },   /* start */
  { LID_STORMYASCENT,  { 2560000, -18125568, 101632 }, TWO_BOXES_LEFT },  /* start */
  { LID_STORMYASCENT,  { 2560000, -6861568, -154368 }, ON_PLAYER_ONE },  /* checkpoint 54 */
  { LID_STORMYASCENT,  { 21913600, -6963968, -154368 }, ON_PLAYER_ONE }, /* checkpoint 108 */
  { LID_STORMYASCENT,  { 34611200, -1946368, -154368 }, ON_PLAYER_ONE }, /* checkpoint 66 */
  { LID_THEGREATGATE,  { 11570944, -12697600, 306944 }, ONE_AND_A_HALF_BOXES_RIGHT }, /* start */
  { LID_NATIVEFORTRESS, { 11570944, -12697600, 307200 }, ONE_AND_A_HALF_BOXES_RIGHT }, /* start */
  { LID_ROADTONOWHERE, { 0, 409600, 307200 }, ONE_AND_A_HALF_BOXES_RIGHT },  /* start */
  { LID_GENERATORROOM, { 818944, 409088, -179200 }, ONE_AND_A_HALF_BOXES_AWAY }, /* start */
  { LID_PINSTRIPE,     { -384512, 3072, 893696 }, ONE_BOX_RIGHT },        /* start */
  { LID_THEHIGHROAD,   { 0, 409600, -6963200 }, TWO_BOXES_RIGHT_ONE_NEARER }, /* start */
  { LID_SUNSETVISTA,   { 13670400, -21299968, 204544 }, TWO_BOXES_LEFT }, /* checkpoint 49 */
  { LID_SUNSETVISTA,   { 29491200, -21094400, 50944 }, TWO_BOXES_LEFT },  /* checkpoint 91 */
  { LID_SUNSETVISTA,   { 24883200, -15463168, -512256 }, ON_PLAYER_ONE }, /* checkpoint 108 */
};

static int AddNeighbors(entry *zone, entry **zones, int count) {
  zone_header *header;
  int i;

  header = (zone_header*)zone->items[0];
  for (i=0;i<header->neighbor_count;i++)
    count = CoopAddZone(zones, count, NSLookup(&header->neighbors[i]));
  return count;
}

/* the zones next to the camera's, and in co-op next to the player obj's own:
   he can be too far from the camera for its zones to reach his floor */
int CoopZonesToQuery(gool_object *obj, entry **zones) {
  entry *own_zone;
  int count;

  count = AddNeighbors(cur_zone, zones, 0);
  own_zone = obj ? CoopOwnZone(obj) : 0;
  if (own_zone)
    count = AddNeighbors(own_zone, zones, count);
  return count;
}

entry *CoopZoneAt(gool_object *obj, vec *v) {
  entry *neighbor, *own_zone;

  neighbor = ZoneFindNeighbor(cur_zone, v);
  own_zone = CoopOwnZone(obj);
  if (ISERRORCODE(neighbor) && own_zone)
    return ZoneFindNeighbor(own_zone, v);
  return neighbor;
}

/* where player two starts, with player one spawned at one */
vec CoopSpawnTwoBeside(vec one) {
  int spot_count = sizeof(base_spawn_spots) / sizeof(base_spawn_spots[0]);

  return CoopPlayerTwoSpawn(base_spawn_spots, spot_count, ns.ldat->lid, one,
    CoopFloorBelow);
}

static int ScreenShowsOutfits() {
  return CoopScreenShowsOutfits(ns.ldat->lid, TitleScreenShowing());
}

const crash_outfit *CoopOutfitOf(int player_idx) {
  const crash_outfit *outfit;

  if (player_idx == COOP_NOT_A_PLAYER) { return 0; }
  if (!ScreenShowsOutfits()) { return 0; }
  outfit = &game_settings.outfits[player_idx];
  if (OutfitIsCrashsOwn(outfit)) { return 0; }
  return outfit;
}

int CoopShownPlayer(gool_object *obj) {
  if (!ScreenShowsOutfits()) { return COOP_NOT_A_PLAYER; }
  return CoopDrawnAsPlayer(obj, MapFollower());
}

const crash_outfit *CoopPlayerOutfit(gool_object *obj) {
  return CoopOutfitOf(CoopShownPlayer(obj));
}

/* player one on the hog levels, riding on player two's shoulders */
int CoopIsCarried(gool_object *obj) {
  if (CoopPlayerIndex(obj) != COOP_PLAYER_ONE) { return 0; }
  return CoopPlayerTwoCarries(game_settings.two_players, ns.ldat->lid, pbak_state != 0);
}

/* the buttons obj's code reads: a carried player one steers, but player two jumps */
pad CoopPlayerPad(gool_object *obj) {
  if (CoopIsCarried(obj)) { return CoopRidePad(pads[COOP_PLAYER_ONE], pads[COOP_PLAYER_TWO]); }
  return CoopObjectPad(obj);
}
