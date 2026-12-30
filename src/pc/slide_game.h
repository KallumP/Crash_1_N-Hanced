#ifndef _PC_SLIDE_GAME_H_
#define _PC_SLIDE_GAME_H_

#include "gool.h"

extern void SlidePlayerUpdate(gool_object *player);
extern int SlideIsOn(gool_object *obj);
extern int SlideFrame(gool_object *obj);
/* whether he's steered by SlideSteer: sliding, or in the spin out of a slide */
extern int SlideSteers(gool_object *obj);
/* the d-pad's hold on such a player's heading and speed; way is the way it's held, if it is */
extern void SlideSteer(gool_object *player, int is_held, int32_t way, int32_t ticks);
/* leans a player spinning out of a slide the way he goes, to be drawn: whoever calls it puts his rot back */
extern void SlideLeanSpin(gool_object *obj);
/* plays the slide's sound in place of the spin's; 0 for any other sound */
extern int SlidePlaysSound(gool_object *obj, eid_t *adio);

#endif /* _PC_SLIDE_GAME_H_ */
