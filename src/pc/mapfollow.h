#ifndef _PC_MAPFOLLOW_H_
#define _PC_MAPFOLLOW_H_

#include "common.h"
#include "geom.h"
#include "gool.h"

/*
 * co-op on the island map (pc): player two's crash trails player one along the
 * spots he walked, a follow distance behind him, looking as he does; only
 * player one controls the map
 */
#define MAP_TRAIL_LENGTH    128     /* spots kept; enough to reach back the follow distance */
#define MAP_FOLLOW_DISTANCE 0x6000  /* how far behind player one his follower walks: just over the map crash's shoulders */
#define MAP_FACING_RIGHT    1       /* facing_x: he faces along x */
#define MAP_FACING_LEFT     -1      /* facing_x: he faces back along x */
#define MAP_JUMP_DISTANCE   0x18000 /* a move further than this in a frame is the game placing him, not a walk */

typedef struct {
  vec trans;
  ang rot;
} map_trail_spot;

typedef struct {
  map_trail_spot spots[MAP_TRAIL_LENGTH];
  int newest; /* index of the newest spot */
  int count;
} map_trail;

extern void MapTrailReset(map_trail *trail);
extern void MapTrailRecord(map_trail *trail, vec *trans, ang *rot, int32_t facing_x);
extern map_trail_spot *MapTrailBehind(map_trail *trail, uint32_t distance);
extern void MapFollowerPose(gool_object *follower, gool_object *leader, map_trail_spot *spot);

/* mapfollow_game.c */
extern void MapFollowerForget(gool_object *obj); /* 0: whatever it is */
extern int MapFollowerPoses(gool_object *obj);
extern gool_object *MapFollower(); /* 0 while there's none */

#endif /* _PC_MAPFOLLOW_H_ */
