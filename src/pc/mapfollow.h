#ifndef _PC_MAPFOLLOW_H_
#define _PC_MAPFOLLOW_H_

#include "common.h"
#include "geom.h"
#include "gool.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * co-op on the title level and the level end screen (pc): a second crash, drawn
 * as player two, in player one's pose. on the island map he walks player one's
 * path, and only player one controls the map; on the main menu and the level end
 * screen he stands beside him (see titlepair.h and levelendpair.h)
 */
#define MAP_TRAIL_LENGTH    128     /* spots kept: at the map crash's walking pace, many follow distances */
#define MAP_FOLLOW_DISTANCE 0x6000  /* the follower's gap from player one: just over the map crash's shoulders */
#define MAP_JUMP_DISTANCE   0x18000 /* a move further than this in a frame is the game placing him, not a walk */

typedef struct {
  vec trans;
  ang rot;
} map_trail_spot;

typedef struct {
  map_trail_spot spots[MAP_TRAIL_LENGTH];
  int newest;
  int count;
} map_trail;

extern void MapTrailReset(map_trail *trail);
extern void MapTrailRecord(map_trail *trail, vec *trans, ang *rot);
extern map_trail_spot MapTrailSpotBehind(map_trail *trail, uint32_t distance);
extern map_trail_spot MapFollowerSpotBeside(vec trans, ang rot, int32_t gap);
extern void MapFollowerCopyPose(gool_object *follower, gool_object *leader, map_trail_spot spot);

extern void MapFollowerClear();
extern void MapFollowerForget(gool_object *obj);
extern void MapFollowerTrack();
extern int MapFollowerPosed(gool_object *obj);
extern gool_object *MapFollower();
extern int MapFollowerIsInPair(gool_object *obj);

#ifdef __cplusplus
}
#endif

#endif /* _PC_MAPFOLLOW_H_ */
