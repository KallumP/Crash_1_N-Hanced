#ifndef _PC_THIRDPERSON_H_
#define _PC_THIRDPERSON_H_

#include "firstperson.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * third person (pc): with the third_person setting on, and first person off,
 * a level is drawn from just behind player one. it's first person's look
 * (firstperson.h) with the eye swung back round his head along it, so he's
 * seen, and moves the way it looks
 */
extern int ThirdPersonIsOn(int first_person_setting, int third_person_setting);

/* how far behind his head the camera is: 3.5 boxes */
#define THIRD_PERSON_DISTANCE 0x57800
/* looking down swings it up over his head, looking up down behind him */
extern vec ThirdPersonCamera(const vec *player_trans, const first_person_look *look);

#ifdef __cplusplus
}
#endif

#endif /* _PC_THIRDPERSON_H_ */
