#ifndef _PC_SEQUEL_NAMES_H_
#define _PC_SEQUEL_NAMES_H_

#include "ns.h"

/*
 * what a converted model and its texture pages are called: their own names, the last letter changed for one that says
 * which game they're from and what they are, as all three games have a Cr10G. by that letter's number:
 *   2, 3            a crash 2 or 3 model
 *   12, 13          a texture page of its level's
 *   20-23, 30-33    a page made for the model
 */
#define SEQUEL_LEVEL_PAGE_LETTERS 10
#define SEQUEL_OWN_PAGE_LETTERS   10 /* for each game */

static inline eid_t SequelLastLetter(eid_t name, int letter) {
  return (name & ~(0x3Fu << 1)) | ((uint32_t)letter << 1);
}

static inline eid_t SequelModelName(eid_t model, int game) {
  return SequelLastLetter(model, game);
}

static inline eid_t SequelPageName(eid_t page, int game) {
  return SequelLastLetter(page, SEQUEL_LEVEL_PAGE_LETTERS + game);
}

static inline eid_t SequelOwnPageName(eid_t model, int game, int idx) {
  return SequelLastLetter(model, game * SEQUEL_OWN_PAGE_LETTERS + idx);
}

#endif /* _PC_SEQUEL_NAMES_H_ */
