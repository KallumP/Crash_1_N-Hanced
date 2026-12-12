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

static void PushBehind(map_trail *trail, vec *trans, ang *rot, int32_t facing_x) {
  vec behind;

  behind = *trans;
  behind.x -= facing_x * MAP_FOLLOW_DISTANCE;
  Push(trail, &behind, rot);
}

void MapTrailRecord(map_trail *trail, vec *trans, ang *rot, int32_t facing_x) {
  if (trail->count && SameSpot(&trail->spots[trail->newest].trans, trans)) { return; }
  if (trail->count && ApxDist(&trail->spots[trail->newest].trans, trans) > MAP_JUMP_DISTANCE)
    MapTrailReset(trail); /* the game placed him there: the follower goes with him */
  if (!trail->count)
    PushBehind(trail, trans, rot, facing_x);
  Push(trail, trans, rot);
}

static int Before(int idx) {
  return (idx + MAP_TRAIL_LENGTH - 1) % MAP_TRAIL_LENGTH;
}

map_trail_spot *MapTrailBehind(map_trail *trail, uint32_t distance) {
  uint32_t walked;
  int idx, back;

  walked = 0;
  idx = trail->newest;
  for (back=1;back<trail->count && walked<distance;back++) {
    walked += ApxDist(&trail->spots[idx].trans, &trail->spots[Before(idx)].trans);
    idx = Before(idx);
  }
  return &trail->spots[idx];
}

void MapFollowerPose(gool_object *follower, gool_object *leader, map_trail_spot *spot) {
  follower->global = leader->global;
  follower->zone = leader->zone;
  follower->colors = leader->colors;
  follower->scale = leader->scale;
  follower->status_b = leader->status_b & ~GOOL_FLAG_COLLIDABLE;
  follower->anim_seq = leader->anim_seq;
  follower->anim_frame = leader->anim_frame;
  follower->anim_stamp = leader->anim_stamp;
  follower->trans = spot->trans;
  follower->rot = spot->rot;
}
