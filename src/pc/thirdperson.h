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
extern vec ThirdPersonCamera(const vec *player_trans, const first_person_look *look);

/* looking down at him from above: 22 degrees */
#define THIRD_PERSON_START_PITCH -0x100
/* 67 degrees down puts the camera almost over his head */
#define THIRD_PERSON_PITCH_DOWN  0x300
/* 17 degrees up, the camera is still a box above his feet */
#define THIRD_PERSON_PITCH_UP    0xC0
extern first_person_look ThirdPersonLookAlong(const ang *camera_rot);
extern void ThirdPersonKeepPitch(first_person_look *look);

#endif /* _PC_THIRDPERSON_H_ */
