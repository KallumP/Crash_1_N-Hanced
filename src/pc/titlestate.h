#ifndef _PC_TITLESTATE_H_
#define _PC_TITLESTATE_H_

/*
 * the title level's screens (pc): which one title_state asks for, and title->state shows
 */
#define NO_TITLE_SCREEN       0
#define TITLE_STATE_MAIN_MENU 5
#define TITLE_STATE_OPTIONS   6
#define TITLE_STATE_GAME_OVER 12
#define TITLE_STATE_PASSWORD  13
#define TITLE_STATE_MAP       15 /* the island map */

#ifdef __cplusplus
extern "C" {
#endif

extern int TitleMapIsUp();
extern int TitleScreenShowing();
extern int TitleHasFadedOut();

#ifdef __cplusplus
}
#endif

#endif /* _PC_TITLESTATE_H_ */
