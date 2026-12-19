#ifndef _PC_THIRDPERSON_H_
#define _PC_THIRDPERSON_H_

#include "firstperson.h"

/*
 * third person (pc): first person's look (firstperson.h), with the camera
 * placed behind player one's head along it, so he's seen
 */
extern int ThirdPersonIsOn(const pc_settings *settings);

extern int ThirdPersonOrFirstPersonIsOn(const pc_settings *settings);
/* manually_controlled_camera: the player's look stands in for the game's own
   camera just now */
extern int ThirdPersonFirstPersonCameraOn(
  int manually_controlled_camera,
  const pc_settings *settings);
extern first_person_look ThirdPersonStartingLook(
  const pc_settings *settings,
  const ang *camera_rot);
/* a replayed look too, which may have been recorded in first person */
extern void ThirdPersonKeepLookInRange(first_person_look *look, const pc_settings *settings);

/* looking down at him from above: 22 degrees */
#define THIRD_PERSON_START_PITCH -0x100
/* 67 degrees down: the camera is high over him, still behind him */
#define THIRD_PERSON_PITCH_LOWEST  -0x300
/* 60 degrees up: the camera's low behind him, stopped short of the floor */
#define THIRD_PERSON_PITCH_HIGHEST 0x2AA
extern void ThirdPersonLimitPitch(first_person_look *look);

/* 3.5 boxes */
#define THIRD_PERSON_DISTANCE 0x57800
extern vec ThirdPersonCameraBehindHead(const vec *head, const ang *view_rotation);
/*
 * he's moved and drawn after the camera is placed each game frame, so it's
 * placed round where he'll be if he moves as he did last frame. started again
 * (put somewhere, or the look just begun), he's where he is
 */
extern vec ThirdPersonLeadPosition(const vec *now, const vec *before, int started_again);

typedef struct {
  int (*solid_at)(const vec *point, void *context);
  void *context;
} third_person_solid;
/* a quarter box: the camera's tried this far apart, out from his head */
#define THIRD_PERSON_SOLID_STEP 0x6400
/* steps short of the first solid one it stops: a quarter to a half box from a wall */
#define THIRD_PERSON_WALL_GAP_STEPS 2
/* from his head out to where it would be, as far as it can go */
extern vec ThirdPersonCameraClearOfSolid(
  const vec *head,
  const vec *wanted,
  const third_person_solid *solid);
/* looking up, the camera comes down no lower than this above his feet */
#define THIRD_PERSON_FEET_CLEARANCE 0x6400
/* behind his head, clear of solid */
extern vec ThirdPersonPlacedCamera(
  const vec *head,
  const ang *view_rotation,
  const third_person_solid *solid);

/*
 * between game frames the camera's place is tweened in a straight line, which
 * on a fast turn cuts in close to his head: it's placed round his tweened head
 * instead
 */
extern vec ThirdPersonTweenedCamera(
  const vec *head_before,
  const vec *head_now,
  const ang *view_rotation,
  int32_t alpha,
  const third_person_solid *solid);

/* nearer his head than this, the camera's inside his model: a box */
#define THIRD_PERSON_HIDES_PLAYER_WITHIN 0x19000
extern int ThirdPersonCameraHidesPlayer(const vec *camera, const vec *head);

/* a leaf of a zone's octree as a query gives it: its type in bits 0-2, its subtype in bits 3-8 */
#define THIRD_PERSON_LEAF_FLOOR    1
#define THIRD_PERSON_LEAF_EVENT    3
#define THIRD_PERSON_LEAF_EVENT_TOO 4
/* subtypes 1 to this are events, such as pits */
#define THIRD_PERSON_LAST_EVENT_SUBTYPE 38
/* solid as Crash's walls take it (PlotQueryWalls in src/solid.c, unflagged) */
extern int ThirdPersonLeafIsSolid(uint16_t leaf);

/* the game's enemy list takes objects of this category (GoolObjectInit in src/gool.cpp) */
#define THIRD_PERSON_ENEMY_CATEGORY 0x300
typedef struct {
  int view_on; /* the third person camera is the camera just now */
  int is_player;
  int on_screen_plane;
  uint32_t category;
} third_person_object;
/* when it's between the camera and him; what can hurt him stays drawn */
extern int ThirdPersonMayLeaveOut(const third_person_object *object);

/* whether a bound, in the level's coordinates, is in the way from one point to another */
extern int ThirdPersonBoundCrossesLine(const bound *b, const vec *from, const vec *to);

#endif /* _PC_THIRDPERSON_H_ */
