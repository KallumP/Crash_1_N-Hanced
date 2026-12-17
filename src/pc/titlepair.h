#ifndef _PC_TITLEPAIR_H_
#define _PC_TITLEPAIR_H_

#include "common.h"
#include "geom.h"
#include "gool.h"
#include "mapfollow.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * co-op on the title's main menu (pc): both players side by side, player two as the
 * title's follower (mapfollow.h), drawn waist up between the menu and the screen's
 * right edge. its camera is fixed, so these are world units as seen from it
 */
#define TITLE_PAIR_GAP   0x1A000 /* player two's gap to player one, to his left on screen: shoulder to shoulder */
/* the title's crash is a close-up: moved this far right, down and back from the camera, both fit waist up */
#define TITLE_PAIR_RIGHT 0x18000
#define TITLE_PAIR_DOWN  0xC000
#define TITLE_PAIR_BACK  0x30000

extern map_trail_spot TitlePairSpotBeside(vec trans, ang rot);
extern vec TitlePairShownAt(vec trans);

extern int TitlePairIsUp();
extern void TitlePairTransform(gool_object *obj);

#ifdef __cplusplus
}
#endif

#endif /* _PC_TITLEPAIR_H_ */
