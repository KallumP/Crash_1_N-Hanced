/*
 * a crash 2 or 3 level's pages. see sequel_level.h
 */
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include "sequel_level.h"
#include "sequel_model.h"

/* the chunk at at into out; its size in the file, or 0 if it isn't a whole chunk */
static size_t Chunk(const uint8_t *at, const uint8_t *end, uint8_t *out) {
  if (end - at < 2) { return 0; }
  if (SequelRead16(at, 0) != MAGIC_PAGE || end - at < PAGE_SIZE) { return 0; }
  memcpy(out, at, PAGE_SIZE);
  return PAGE_SIZE;
}

/* every chunk, each a page; 0 if any is broken, or there are none */
uint8_t *SequelLevelPages(const uint8_t *nsf, size_t size, size_t *pages_size) {
  const uint8_t *at, *end;
  uint8_t *pages, *grown;
  size_t count, used;

  pages = 0;
  count = 0;
  end = nsf + size;
  for (at=nsf;at<end;at+=used) {
    if (!(grown = (uint8_t*)realloc(pages, (count + 1) * PAGE_SIZE))) { break; }
    pages = grown;
    if (!(used = Chunk(at, end, pages + count * PAGE_SIZE))) { break; }
    count++;
  }
  if (at != end || !count) {
    free(pages);
    return 0;
  }
  *pages_size = count * PAGE_SIZE;
  return pages;
}
