#ifndef _PC_EASYMODE_GAME_H_
#define _PC_EASYMODE_GAME_H_

#include "easymode.h"

#ifdef __cplusplus
extern "C" {
#endif

extern easy_mode_boxes easy_boxes;
extern easy_mode_counts easy_counts;

/* easy mode, but not in a demo, which plays as it was recorded */
extern int EasyModeOn(void);

#ifdef __cplusplus
}
#endif

#endif /* _PC_EASYMODE_GAME_H_ */
