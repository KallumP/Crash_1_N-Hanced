#ifndef _PC_MAPFOLLOW_H_
#define _PC_MAPFOLLOW_H_

#include "common.h"
#include "geom.h"
#include "gool.h"

/*
 * co-op on the title level (pc): a second crash, drawn as player two, in player
 * one's pose. on the island map he walks player one's path, and only player one
 * controls the map; on the main menu he stands beside him
 */
#define MAP_TRAIL_LENGTH    128     /* spots kept: at the map crash's walking pace, many follow distances */
#define MAP_FOLLOW_DISTANCE 0x6000  /* the follower's gap from player one: just over the map crash's shoulders */
#define MAP_JUMP_DISTANCE   0x18000 /* a move further than this in a frame is the game placing him, not a walk */
#define TITLE_PAIR_GAP      0x1A000 /* player two's gap to player one's left on the main menu: shoulder to shoulder */
/* the title's crash is a close-up: drawn this far right, down and back, both players fit waist up between the menu
   and the screen's right edge */
#define TITLE_PAIR_RIGHT    0x18000
#define TITLE_PAIR_DOWN     0xC000
#define TITLE_PAIR_BACK     0x30000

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
extern map_trail_spot MapFollowerSpotBeside(vec *trans, ang *rot);
extern vec TitlePairShownAt(vec trans);
extern void MapFollowerCopyPose(gool_object *follower, gool_object *leader, map_trail_spot spot);

extern void MapFollowerClear();
extern void MapFollowerForget(gool_object *obj);
extern void MapFollowerTrack();
extern int MapFollowerPosed(gool_object *obj);
extern gool_object *MapFollower();
extern int TitlePairIsUp();
extern vec TitlePairShownTrans(gool_object *obj);

#endif /* _PC_MAPFOLLOW_H_ */
