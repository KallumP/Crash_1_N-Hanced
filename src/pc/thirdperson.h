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

#ifdef __cplusplus
}
#endif

#endif /* _PC_THIRDPERSON_H_ */
