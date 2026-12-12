#ifndef _PC_TITLESTATE_H_
#define _PC_TITLESTATE_H_

/*
 * the title level's screens (pc): which one title_state asks for, and title->state shows
 */
#define TITLE_STATE_MAIN_MENU 5
#define TITLE_STATE_MAP       15 /* the island map */

extern int TitleMapIsUp();
extern int TitleMainMenuIsUp();

#endif /* _PC_TITLESTATE_H_ */
