/*
 * each level polygon's texture, looked up once. see texmemo.h
 */
#include <string.h>
#include "texmemo.h"

void TextureMemoForget(texture_memo *memo) {
}

void TextureMemoKeep(texture_memo *memo, int world, int polygon, uint32_t key, uint32_t generation, int texid,
  const fvec uvs[3]) {
}

int TextureMemoFind(const texture_memo *memo, int world, int polygon, uint32_t key, uint32_t generation,
  int *texid, fvec uvs[3]) {
  return 0;
}
