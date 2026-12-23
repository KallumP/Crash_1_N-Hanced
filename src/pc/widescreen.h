#ifndef _PC_WIDESCREEN_H_
#define _PC_WIDESCREEN_H_

#include "gool.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * widescreen (pc): with the widescreen setting on, a level's picture is as
 * wide as the window, showing more of the level at each side. the title, its
 * map and the screens between levels are made for a 4:3 picture, and keep it
 */
extern int WidescreenApplies(int setting_on, int lid);

/*
 * the newest hud token blinks by jumping between its slot and this x on the
 * screen plane (centred on 0), just past a 4:3 picture's right edge but inside
 * a wide one. 4 times as far is past the edge of any window up to 5:1
 */
#define SCREEN_PLANE_BLINK_OFF_X   76800
#define SCREEN_PLANE_WIDE_HIDDEN_X (SCREEN_PLANE_BLINK_OFF_X * 4)

extern int32_t WidescreenKeepOffScreen(int32_t x);
extern int WidescreenKeepsHudOffScreen(int wide_level, uint32_t status_b);

/*
 * a level's backdrop (a sky kept around the camera) and the bridge levels'
 * mist on the screen are made to fill a 4:3 picture, so in a wider one they
 * stretch sideways to fill that
 */
#define BRIDGE_EXEC_EID 0x4ada46cd /* BridC: The High Road's and Road to Nowhere's */

extern int32_t WidescreenStretchX(int32_t x, int picture_columns);
extern int WidescreenStretchesOnScreen(int wide_level, uint32_t exec_eid, uint32_t status_b);

/*
 * in the game (widescreen_game.cpp). a sort list has only the polygons a 4:3
 * picture shows, so while a level is wide every polygon is drawn instead
 * (gfx/everypoly.h), from WidescreenGameDrawEveryPolygon until
 * WidescreenGameDrawSortListsAgain
 */
extern int WidescreenGameApplies(void);
extern void WidescreenGameDrawEveryPolygon(void);
extern void WidescreenGameDrawSortListsAgain(void);

extern void WidescreenGameTransform(gool_object *obj);

#ifdef __cplusplus
}
#endif

#endif /* _PC_WIDESCREEN_H_ */
