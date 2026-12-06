#ifndef _PC_FIRSTPERSON_H_
#define _PC_FIRSTPERSON_H_

#include "common.h"
#include "geom.h"

/*
 * first person (pc): with the first_person setting on, a level is drawn from
 * player one's eyes. the game keeps its own camera for everything else: which
 * part of the level is loaded and drawn, and what its objects do
 */
#define FIRST_PERSON_EYE_HEIGHT 0x28000 /* above his feet: 1.6 boxes, of the 1.9 he stands */

extern vec FirstPersonEye(const vec *player_trans);

#endif /* _PC_FIRSTPERSON_H_ */
