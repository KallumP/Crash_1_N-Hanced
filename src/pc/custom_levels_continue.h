#ifndef _PC_CUSTOM_LEVELS_CONTINUE_H_
#define _PC_CUSTOM_LEVELS_CONTINUE_H_

/*
 * Yes on the game over screen (pc): after a custom level it starts that level again, where the
 * original game's script only knows how to go to the island map
 */
extern int YesRestartsCustomLevel(int level_left, int title_screen, int next_title_screen);

extern void CustomContinueLeaveLevel();
extern void CustomContinueRestartLevel();

#endif /* _PC_CUSTOM_LEVELS_CONTINUE_H_ */
