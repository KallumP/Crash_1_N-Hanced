/*
 * borrowing in the game: reading another level's files. see borrow.h
 */
#include <stdio.h>
#include <stdlib.h>
#include "borrow.h"

/* the level's uncompressed pages, as the game loads them; 0 if they can't be read */
uint8_t *BorrowLevelPages(uint32_t lid, size_t *size) {
  char nsd_name[256];

  snprintf(nsd_name, sizeof(nsd_name), "%s", NSGetFilename(0, lid)); /* its next call writes over it */
  return BorrowReadLevelPages(nsd_name, NSGetFilename(1, lid), size);
}
