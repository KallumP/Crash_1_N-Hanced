#ifndef _PC_WIDESCREEN_H_
#define _PC_WIDESCREEN_H_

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
 * in the game (widescreen_game.c). a sort list has only the polygons a 4:3
 * picture shows, so while a level is wide every polygon is drawn instead
 * (gfx/everypoly.h), from WidescreenGameDrawEveryPolygon until
 * WidescreenGameDrawSortListsAgain
 */
extern int WidescreenGameApplies(void);
extern void WidescreenGameDrawEveryPolygon(void);
extern void WidescreenGameDrawSortListsAgain(void);

#ifdef __cplusplus
}
#endif

#endif /* _PC_WIDESCREEN_H_ */
