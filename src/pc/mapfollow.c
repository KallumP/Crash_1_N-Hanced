#include "mapfollow.h"
#include "../math.h"

void MapTrailReset(map_trail *trail) {
  trail->newest = 0;
  trail->count = 0;
}

static int SameSpot(vec *a, vec *b) {
  return a->x == b->x && a->y == b->y && a->z == b->z;
}

static void Push(map_trail *trail, vec *trans, ang *rot) {
  map_trail_spot *spot;

  if (trail->count)
    trail->newest = (trail->newest + 1) % MAP_TRAIL_LENGTH;
  if (trail->count < MAP_TRAIL_LENGTH)
    trail->count++;
  spot = &trail->spots[trail->newest];
  spot->trans = *trans;
  spot->rot = *rot;
}

/* +x, as CoopSpawnBeside puts player two in a level: the follower starts beside player one, not inside him */
static void PushStartSpot(map_trail *trail, vec *trans, ang *rot) {
  vec beside;

  beside = *trans;
  beside.x += MAP_FOLLOW_DISTANCE;
  Push(trail, &beside, rot);
}

static vec *NewestTrans(map_trail *trail) {
  return &trail->spots[trail->newest].trans;
}

void MapTrailRecord(map_trail *trail, vec *trans, ang *rot) {
  if (trail->count && SameSpot(NewestTrans(trail), trans)) { return; }
  if (trail->count && ApxDist(NewestTrans(trail), trans) > MAP_JUMP_DISTANCE)
    MapTrailReset(trail); /* the follower goes with player one */
  if (!trail->count)
    PushStartSpot(trail, trans, rot);
  Push(trail, trans, rot);
}

static int Before(int idx) {
  return (idx + MAP_TRAIL_LENGTH - 1) % MAP_TRAIL_LENGTH;
}

static int32_t Along(int32_t from, int32_t to, uint32_t part, uint32_t whole) {
  return from + (int32_t)((int64_t)(to - from) * part / whole);
}

/* part of the way from one spot to the next, facing as the nearer one */
static map_trail_spot Between(map_trail_spot *nearer, map_trail_spot *further, uint32_t part, uint32_t whole) {
  map_trail_spot spot;

  spot = *nearer;
  if (!whole) { return spot; }
  spot.trans.x = Along(nearer->trans.x, further->trans.x, part, whole);
  spot.trans.y = Along(nearer->trans.y, further->trans.y, part, whole);
  spot.trans.z = Along(nearer->trans.z, further->trans.z, part, whole);
  return spot;
}

map_trail_spot MapTrailSpotBehind(map_trail *trail, uint32_t distance) {
  map_trail_spot *nearer, *further;
  uint32_t walked, length;
  int idx, back;

  walked = 0;
  idx = trail->newest;
  for (back=1;back<trail->count;back++) {
    nearer = &trail->spots[idx];
    further = &trail->spots[Before(idx)];
    length = ApxDist(&nearer->trans, &further->trans);
    if (walked + length >= distance)
      return Between(nearer, further, distance - walked, length);
    walked += length;
    idx = Before(idx);
  }
  return trail->spots[idx];
}

map_trail_spot MapFollowerSpotBeside(vec *trans, ang *rot) {
  map_trail_spot spot;

  spot.trans = *trans;
  spot.trans.x -= TITLE_PAIR_GAP;
  spot.rot = *rot;
  return spot;
}

vec TitlePairShownAt(vec trans) {
  trans.x += TITLE_PAIR_RIGHT;
  trans.y -= TITLE_PAIR_DOWN;
  trans.z -= TITLE_PAIR_BACK;
  return trans;
}

void MapFollowerCopyPose(gool_object *follower, gool_object *leader, map_trail_spot spot) {
  follower->global = leader->global;
  follower->zone = leader->zone;
  follower->colors = leader->colors;
  follower->scale = leader->scale;
  follower->status_b = leader->status_b & ~GOOL_FLAG_COLLIDABLE;
  follower->anim_seq = leader->anim_seq;
  follower->anim_frame = leader->anim_frame;
  follower->anim_stamp = leader->anim_stamp;
  follower->trans = spot.trans;
  follower->rot = spot.rot;
}
