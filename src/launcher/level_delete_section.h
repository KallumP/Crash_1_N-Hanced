#ifndef _LAUNCHER_LEVEL_DELETE_SECTION_H_
#define _LAUNCHER_LEVEL_DELETE_SECTION_H_

#include "levels.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * deleting a custom level from the levels tab: a row's Delete button asks first,
 * in a popup
 */

/* asks about the level at index in levels; the popup opens when it's next drawn */
extern void AskToDeleteLevel(const custom_levels *levels, int index);
/* the popup, drawn outside the level list so its id matches the one opening it;
   the name of the level the player said yes to deleting, or 0 */
extern const char *DrawLevelDeletePopup(void);
/* deletes the level said yes to, and takes it off the title screen */
extern void DeleteAskedLevel(const char *repo);
extern void DrawLevelDeleteProblem(void);
extern void ForgetLevelDeleteProblem(void);

#ifdef __cplusplus
}
#endif

#endif /* _LAUNCHER_LEVEL_DELETE_SECTION_H_ */
