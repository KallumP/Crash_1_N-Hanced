/*
 * each level polygon's texture, looked up once. see texmemo.h
 */
#include <string.h>
#include "texmemo.h"

static int InMemo(int world, int polygon) {
  return world >= 0 && world < TEXTURE_MEMO_WORLDS && polygon >= 0 && polygon < TEXTURE_MEMO_POLYGONS;
}

void TextureMemoForget(texture_memo *memo) {
  memset(memo, 0, sizeof(*memo));
}

/* a polygon's texture, kept for its key (its texture info and page) while the texture cache is at generation */
void TextureMemoKeep(texture_memo *memo, int world, int polygon, uint32_t key, uint32_t generation, int texid,
  const fvec uvs[3]) {
  texture_memo_entry *entry;

  if (!InMemo(world, polygon)) { return; }
  entry = &memo->entries[world][polygon];
  entry->key = key;
  entry->generation = generation;
  entry->texid = texid;
  memcpy(entry->uvs, uvs, sizeof(entry->uvs));
  entry->kept = 1;
}

/* the polygon's texture, if it was kept for the same key at the same generation */
int TextureMemoFind(const texture_memo *memo, int world, int polygon, uint32_t key, uint32_t generation,
  int *texid, fvec uvs[3]) {
  const texture_memo_entry *entry;

  if (!InMemo(world, polygon)) { return 0; }
  entry = &memo->entries[world][polygon];
  if (!entry->kept || entry->key != key || entry->generation != generation) { return 0; }
  *texid = entry->texid;
  memcpy(uvs, entry->uvs, sizeof(entry->uvs));
  return 1;
}
