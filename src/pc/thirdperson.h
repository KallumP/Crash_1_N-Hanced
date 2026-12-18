#ifndef _PC_THIRDPERSON_H_
#define _PC_THIRDPERSON_H_

#include "firstperson.h"

/*
 * third person (pc): with the third_person setting on, and first person off,
 * a level is drawn from just behind player one. it's first person's look
 * (firstperson.h) with the eye swung back round his head along it, so he's
 * seen, and moves the way it looks
 */
extern int ThirdPersonIsOn(const pc_settings *settings);

/* the look is the camera with either on */
extern int ThirdPersonOrFirstPersonIsOn(const pc_settings *settings);
/* view_is_camera: the look stands in for the game's camera just now */
extern int ThirdPersonViewIsInHisHead(int view_is_camera, const pc_settings *settings);
extern first_person_look ThirdPersonStartingLook(
  const pc_settings *settings,
  const ang *camera_rot);
/* a replayed look too, which may have been recorded in first person */
extern void ThirdPersonKeepLookInRange(first_person_look *look, const pc_settings *settings);

/* how far behind his head the camera is: 3.5 boxes */
#define THIRD_PERSON_DISTANCE 0x57800
/* looking down swings it up over his head, looking up down behind him */
extern vec ThirdPersonCameraAround(const vec *head, const ang *view_rotation);
/*
 * he's moved and drawn after the camera is placed each game frame, so it's
 * placed round where he'll be if he moves as he did last frame: not where
 * he was. started again (put somewhere, or the look just begun), he's where he is
 */
extern vec ThirdPersonLeadPosition(const vec *now, const vec *before, int started_again);
/*
 * between game frames the camera's place is tweened in a straight line, which
 * on a fast turn cuts in close to his head: it's placed round his tweened head
 * instead, alpha of the way from before to now (tween.h)
 */
extern vec ThirdPersonTweenedCamera(
  const vec *head_before,
  const vec *head_now,
  const ang *view_rotation,
  int32_t alpha);

/* looking down at him from above: 22 degrees */
#define THIRD_PERSON_START_PITCH -0x100
/* 67 degrees down: the camera is high over him, still behind him */
#define THIRD_PERSON_PITCH_LOWEST  -0x300
/* 17 degrees up, the camera is still a box above his feet */
#define THIRD_PERSON_PITCH_HIGHEST 0xC0
extern void ThirdPersonLimitPitch(first_person_look *look);

#endif /* _PC_THIRDPERSON_H_ */
