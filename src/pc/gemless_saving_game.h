#ifndef _PC_GEMLESS_SAVING_GAME_H_
#define _PC_GEMLESS_SAVING_GAME_H_

#include "gemless_saving.h"

extern uint32_t GemlessSavingOnStateChange(gool_object *obj, uint32_t state);
extern uint32_t GemlessSavingReadLevelCount(gool_object *reader);
extern int TryRedirectToLevelEndScreen(gool_object *obj, uint32_t requested_lid);

#endif /* _PC_GEMLESS_SAVING_GAME_H_ */
