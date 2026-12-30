#ifndef _PC_ENTRY_NAME_H_
#define _PC_ENTRY_NAME_H_

#include <SDL2/SDL.h>
#include "common.h"
#include "standin.h"

static const char entry_name_letters[] = "0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ_!";

/* as NSStringToEID in ns.cpp, for code the launcher links too: it doesn't link ns.cpp */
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

#endif /* _PC_ENTRY_NAME_H_ */
