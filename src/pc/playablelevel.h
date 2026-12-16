#ifndef _PC_PLAYABLELEVEL_H_
#define _PC_PLAYABLELEVEL_H_

#include "common.h"

/*
 * the title (and its map), a level's end screen, the intro and the ending run
 * screens of their own in player one's slot: what's made for a level being
 * played (pc) leaves them as they are
 */
static inline int IsPlayableLevel(int lid) {
  return lid != LID_TITLE
    && lid != LID_LEVELEND
    && lid != LID_INTRO
    && lid != LID_GAMEWIN;
}

#endif /* _PC_PLAYABLELEVEL_H_ */
