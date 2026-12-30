#ifndef _PC_ENTRY_NAME_H_
#define _PC_ENTRY_NAME_H_

#include <SDL2/SDL.h>
#include "common.h"
#include "standin.h"

static const char entry_name_letters[] = "0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ_!";

/* as NSStringToEID and NSEIDToString in ns.cpp, for code the launcher links too: it doesn't link ns.cpp */
static inline eid_t EntryNameToEid(const char *name) {
  const char *letter;
  uint32_t eid;
  int i;

  eid = 0;
  for (i=0;i<STANDIN_NAME_LENGTH && name[i];i++) {
    letter = SDL_strchr(entry_name_letters, name[i]);
    eid = (eid << 6) | (uint32_t)(letter ? letter - entry_name_letters : 0);
  }
  return (eid << 1) | 1;
}

static inline void EntryEidToName(eid_t eid, char name[STANDIN_NAME_LENGTH+1]) {
  int i;

  eid >>= 1;
  for (i=STANDIN_NAME_LENGTH-1;i>=0;i--) {
    name[i] = entry_name_letters[eid & 63];
    eid >>= 6;
  }
  name[STANDIN_NAME_LENGTH] = 0;
}

#endif /* _PC_ENTRY_NAME_H_ */
