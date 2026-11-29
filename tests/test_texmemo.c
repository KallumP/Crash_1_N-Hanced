#include "utest.h"
#include "pc/gfx/texmemo.h"

static texture_memo memo;

static void Uvs(fvec uvs[3], float first) {
  int i;

  for (i=0;i<3;i++) { uvs[i].x = first + i; uvs[i].y = first + 10 + i; }
}

UTEST(texmemo, a_polygons_texture_is_found_once_kept) {
  fvec kept[3], found[3];
  int texid;

  TextureMemoForget(&memo);
  Uvs(kept, 1);
  TextureMemoKeep(&memo, 2, 300, 0xABCD, 7, 42, kept);
  ASSERT_TRUE(TextureMemoFind(&memo, 2, 300, 0xABCD, 7, &texid, found));
  ASSERT_EQ(42, texid);
  ASSERT_EQ(1.0f, found[0].x);
  ASSERT_EQ(13.0f, found[2].y);
}

UTEST(texmemo, a_polygon_never_kept_isnt_found) {
  fvec found[3];
  int texid;

  TextureMemoForget(&memo);
  ASSERT_FALSE(TextureMemoFind(&memo, 2, 300, 0xABCD, 7, &texid, found));
}

UTEST(texmemo, a_polygon_with_other_texture_info_isnt_found) {
  fvec kept[3], found[3];
  int texid;

  TextureMemoForget(&memo);
  Uvs(kept, 1);
  TextureMemoKeep(&memo, 2, 300, 0xABCD, 7, 42, kept);
  ASSERT_FALSE(TextureMemoFind(&memo, 2, 300, 0xABCE, 7, &texid, found)); /* another zone's world at that index */
}

UTEST(texmemo, a_polygon_kept_before_the_texture_cache_emptied_isnt_found) {
  fvec kept[3], found[3];
  int texid;

  TextureMemoForget(&memo);
  Uvs(kept, 1);
  TextureMemoKeep(&memo, 2, 300, 0xABCD, 7, 42, kept);
  ASSERT_FALSE(TextureMemoFind(&memo, 2, 300, 0xABCD, 8, &texid, found));
}

UTEST(texmemo, a_polygon_past_the_memo_isnt_kept_or_found) {
  fvec kept[3], found[3];
  int texid;

  TextureMemoForget(&memo);
  Uvs(kept, 1);
  TextureMemoKeep(&memo, TEXTURE_MEMO_WORLDS, 0, 1, 7, 42, kept);
  ASSERT_FALSE(TextureMemoFind(&memo, TEXTURE_MEMO_WORLDS, 0, 1, 7, &texid, found));
}
