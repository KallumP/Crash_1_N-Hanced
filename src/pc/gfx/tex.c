/*
 * texture cache, for paletted texture support
 */
#include "tex.h"
#include "pixel.h"
#include "ns.h"
#include "gfx.h"
#include "pc/outfit.h"

#include "uvmap.h"

#define TEX_TPAGE_GLOBAL_COUNT 8
#define TEX_TPAGE_COUNT        NS_TEXTURE_PAGE_COUNT
#define TEX_TPAGE_MEMSIZE      TEX_TPAGE_COUNT*((1024+512+256)*128)*2*sizeof(uint32_t)
#define TEX_CACHE_BUCKETSIZE   0x8000 /* the whole table: custom levels use thousands of texture regions */

typedef struct _tex_cache_entry {
  int valid;
  texinfo texinfo;
  int texid;
  fvec uvs[4];
  uint32_t hash;
} tex_cache_entry;

typedef struct {
  uint8_t *data;
  rect2 rect;
  int invalid;
  rect2 changed;  /* the part of it to upload when invalid: only what's new, as it's drawn from while uploading */
  int tpage_id;
  int texid;
} tex_atlas;

/*
 * each player in colours of their own draws their textures from an atlas of
 * their own: each texture is copied there, to where it is in its page, with
 * its palette recoloured. 16-colour textures from one page only: crash's are
 * all in his own
 */
#define TEX_OUTFIT_ATLAS_COUNT   2   /* one for each player */
#define TEX_OUTFIT_ATLAS_REGIONS 256 /* crash's models use about 180 between them */
#define TEX_OUTFIT_ATLAS_WIDTH   1024 /* a 16-colour page's size */
#define TEX_OUTFIT_ATLAS_HEIGHT  128
#define TEX_PALETTE_SIZE         16
#define TEX_PAGE_ROW_PALETTES    16  /* clut_y counts rows of these in a 16-colour page */

typedef struct {
  const crash_outfit *outfit; /* 0 while no one has it */
  eid_t tpage;
  int texid;
  int invalid;
  rect2 changed;
  int region_count;
  texinfo regions[TEX_OUTFIT_ATLAS_REGIONS];
  uint32_t data[TEX_OUTFIT_ATLAS_WIDTH*TEX_OUTFIT_ATLAS_HEIGHT];
} tex_outfit_atlas;

static tex_outfit_atlas outfit_atlases[TEX_OUTFIT_ATLAS_COUNT];

typedef struct {
  eid_t eids[TEX_TPAGE_COUNT];
  tex_cache_entry table[TEX_TPAGE_COUNT][0x8000];
  tex_atlas atlases[TEX_TPAGE_COUNT*6];
  uint8_t data[TEX_TPAGE_MEMSIZE];
  tex_create_callback_t create;
  tex_delete_callback_t delete;
  tex_subimage_callback_t subimage;
  /*
  int global_count;
  eid_t global_eids[TEX_TPAGE_GLOBAL_COUNT];
  tpage *global_tpages[TEX_TPAGE_GLOBAL_COUNT];
  */
} tex_cache;

tex_cache cache;
uint32_t texture_generation = 0; /* counts each time the cache empties: a texture found before may have moved */

extern page_struct texture_pages[NS_TEXTURE_PAGE_COUNT];

void TexturesInit(
  tex_create_callback_t create,
  tex_delete_callback_t delete,
  tex_subimage_callback_t subimage) {
  tex_atlas *atlas;
  dim2 outfit_dim;
  uint32_t w;
  uint8_t *data;
  int idx, i, j;

  cache.create = create;
  cache.delete = delete;
  cache.subimage = subimage;
  memset(cache.table, 0, sizeof(cache.table));
  texture_generation++;
  memset(cache.eids, 0, sizeof(cache.eids));
  data = cache.data;
  for (i=0;i<TEX_TPAGE_COUNT;i++) {
    for (j=0;j<6;j++) {
      idx = (i*6)+j;
      w = 1 << (10 - (j%3));
      atlas = &cache.atlases[idx];
      atlas->data = data;
      atlas->rect.w = w;
      atlas->rect.h = 128;
      atlas->invalid = 0;
      atlas->tpage_id = -1; /* not associated with a tpage yet...*/
      atlas->texid = (*cache.create)(atlas->rect.dim, 0);
      data += w*128*sizeof(uint32_t);
    }
  }
  outfit_dim.w = TEX_OUTFIT_ATLAS_WIDTH;
  outfit_dim.h = TEX_OUTFIT_ATLAS_HEIGHT;
  for (i=0;i<TEX_OUTFIT_ATLAS_COUNT;i++) {
    memset(&outfit_atlases[i], 0, sizeof(outfit_atlases[i]));
    outfit_atlases[i].texid = (*cache.create)(outfit_dim, 0);
  }
  // cache.global_count = 0;
}

void TexturesKill() {
  tex_atlas *atlas;
  int i;

  for (i=0;i<TEX_TPAGE_COUNT*6;i++) {
    atlas = &cache.atlases[i];
    (*cache.delete)(atlas->texid);
  }
  for (i=0;i<TEX_OUTFIT_ATLAS_COUNT;i++)
    (*cache.delete)(outfit_atlases[i].texid);
}

/* the pages changed, so the copies are made again when next drawn */
static void TexturesForgetOutfits() {
  int i;

  for (i=0;i<TEX_OUTFIT_ATLAS_COUNT;i++)
    outfit_atlases[i].region_count = 0;
}

/* rect, taken into changed (the part of an atlas to upload) */
static void TextureChanged(rect2 *changed, int invalid, rect2 rect) {
  int x2, y2;

  if (!invalid) {
    *changed = rect;
    return;
  }
  x2 = max(changed->x + changed->w, rect.x + rect.w);
  y2 = max(changed->y + changed->h, rect.y + rect.h);
  changed->x = min(changed->x, rect.x);
  changed->y = min(changed->y, rect.y);
  changed->w = x2 - changed->x;
  changed->h = y2 - changed->y;
}

/* the changed part of an atlas (width w), uploaded: copied out of the atlas's rows into one block */
static void TextureUploadChanged(int texid, uint32_t *data, int w, rect2 changed) {
  static uint32_t block[TEX_OUTFIT_ATLAS_WIDTH*TEX_OUTFIT_ATLAS_HEIGHT];
  int y;

  for (y=0;y<changed.h;y++)
    memcpy(&block[y*changed.w], &data[(changed.y+y)*w + changed.x], changed.w*sizeof(uint32_t));
  (*cache.subimage)(texid, changed, (uint8_t*)block);
}

static void TexturesUpdateOutfits() {
  int i;

  for (i=0;i<TEX_OUTFIT_ATLAS_COUNT;i++) {
    if (!outfit_atlases[i].invalid) { continue; }
    TextureUploadChanged(outfit_atlases[i].texid, outfit_atlases[i].data, TEX_OUTFIT_ATLAS_WIDTH,
      outfit_atlases[i].changed);
    outfit_atlases[i].invalid = 0;
  }
}

void TexturesUpdate() {
  tex_atlas *atlas;
  int i;

  for (i=0;i<TEX_TPAGE_COUNT;i++) {
    /* clear cache entries for any texture pages that are replaced */
    if (texture_pages[i].eid == cache.eids[i]) { continue; }
    memset(cache.table[i], 0, sizeof(cache.table[i]));
    texture_generation++;
    cache.eids[i] = texture_pages[i].eid;
    TexturesForgetOutfits();
  }
  TexturesUpdateOutfits();
  for (i=0;i<TEX_TPAGE_COUNT*6;i++) {
    atlas = &cache.atlases[i];
    if (atlas->invalid) {
      TextureUploadChanged(atlas->texid, (uint32_t*)atlas->data, atlas->rect.w, atlas->changed);
      atlas->invalid = 0;
    }
  }
}


/**
 * retrieves the corresponding texture page [struct] index for a tpag eid
 */
static int TexturePageIdx(entry_ref *tpag) {
  eid_t eid;
  int i;

  if (tpag->is_eid) { eid = tpag->eid; }
  else { eid = tpag->en->eid; }
  for (i=0;i<NS_TEXTURE_PAGE_COUNT;i++) {
    //if (i<cache.global_count && cache.global_eids[i] == eid) { break; }
    if (texture_pages[i].eid == eid) { return i; }
  }
  return -1;
}

/**
 * retrieves the corresponding texture page for a tpag eid
 */
static tpage *TexturePage(entry_ref *tpag) {
  eid_t eid;
  int i, idx;

  eid = tpag->is_eid ? tpag->eid : tpag->en->eid;
  idx = TexturePageIdx((entry_ref*)&eid);
  if (idx == -1) { return 0; }
  //if (idx < cache.global_count) { return cache.global_tpages[idx]; }
  return (tpage*)texture_pages[idx].page;
}

/**
 * retrieves the corresponding texture atlas for a texture page
 */
static tex_atlas *TextureAtlas(tpage *tpage, int color_mode, int semi_trans) {
  tex_atlas *atlas;
  int i, idx;

  i = TexturePageIdx((entry_ref*)&tpage->eid);
  idx = i*6 + (color_mode + (semi_trans == 0 ? 3 : 0));
  atlas = &cache.atlases[idx];
  if (atlas->tpage_id == -1)
    atlas->tpage_id = i;
  return atlas;
}

/**
 * copies a rect of pixels inside a texture page into the texture cache
 *
 * returns id of the corresponding atlas
 */
static int TextureData(tpage *tpage, rect2 rect, pnt2 clut,
  int color_mode, int semi_trans) {
  tex_atlas *atlas;
  uint8_t *data;

  atlas = TextureAtlas(tpage, color_mode, semi_trans);
  data = atlas->data;
  TextureCopy((uint8_t*)tpage, data, 0, 0, &rect, &rect.loc,
    &clut, 1, color_mode, semi_trans);
  TextureChanged(&atlas->changed, atlas->invalid, rect);
  atlas->invalid = 1;
  return atlas->texid;
}

/* where texinfo's texture is in its page, and its uvs there, before they're scaled to an atlas */
static rect2 TextureRegion(texinfo *texinfo, fvec (*uvs)[4]) {
  quad28 quad;
  rect2 rect;
  int i, ppi;

  ppi = (2 << (2 - texinfo->color_mode));
  /* // alternative variant; avoids the large blob of precomputed uvs, but slower
  fw = rgninfo.uv_idx / 25;
  rect.x = ((rgninfo.segment * 32) + rgninfo.xoffs) * ppi;
  rect.y = rgninfo.offs * 4;
  rect.w = 4 << (rgninfo.uv_idx % 5);
  rect.h = 4 << ((rgninfo.uv_idx / 5) % 5);
  for (i=0;i<3;i++) {
    uvs[i].x = (rect.x+(rect.w*((pos_masks[(i<<1)+0]>>fw)&1))) / page_width;
    uvs[i].y = (rect.y+(rect.h*((pos_masks[(i<<1)+1]>>fw)&1))) / 128.0;
  }
  */
  quad = *(quad28*)&uv_map[texinfo->uv_idx];
  rect.x = ((texinfo->segment*32)+texinfo->offs_x)*ppi;
  rect.y = texinfo->offs_y*4;
  rect.w = max3(quad.p[0].x,quad.p[1].x,quad.p[2].x)+1;
  rect.h = max3(quad.p[0].y,quad.p[1].y,quad.p[2].y)+1;
  for (i=0;i<4;i++) {
    (*uvs)[i].x = rect.x+quad.p[i].x;
    (*uvs)[i].y = rect.y+quad.p[i].y;
  }
  return rect;
}

/**
* creates a new texture for the given texinfo
* this may require creating a parent atlas for the texture
*
* returns the id of the parent atlas
* and the uv coordinates of the texture within that atlas
*/
static int TextureNew(texinfo *texinfo, fvec (*uvs)[4]) {
  tex_atlas *atlas;
  tex_cache_entry *table, *entry;
  tpage *tpage;
  rect2 rect;
  pnt2 clut;
  uint32_t hash;
  int i, texid;

  rect = TextureRegion(texinfo, uvs);
  clut.x = texinfo->clut_x;
  clut.y = texinfo->clut_y;
  tpage = TexturePage((entry_ref*)&texinfo->tpage);
  if (tpage == 0) { return -1; }
  atlas = TextureAtlas(tpage, texinfo->color_mode, texinfo->semi_trans);
  for (i=0;i<4;i++) {
    (*uvs)[i].x /= atlas->rect.w;
    (*uvs)[i].y /= atlas->rect.h;
  }
  texid = TextureData(tpage, rect, clut,
    texinfo->color_mode, texinfo->semi_trans);
  hash = texinfo->color_mode<<12|texinfo->segment<<10
        |texinfo->offs_x<<5|texinfo->offs_y;
  table = cache.table[atlas->tpage_id];
  for (i=hash;i<hash+TEX_CACHE_BUCKETSIZE;i++) {
    entry = &table[i%0x8000];
    if (!entry->valid) { break; }
  }
  if (i==hash+TEX_CACHE_BUCKETSIZE) { return -1; }
  entry->valid = 1;
  entry->hash = hash;
  entry->texinfo = *texinfo;
  entry->texid = texid;
  for (i=0;i<4;i++)
    entry->uvs[i] = (*uvs)[i];
  return texid;
}

/* outfit's atlas: the one it has, or else it takes a free one; 0 if none is free */
static tex_outfit_atlas *TextureOutfitAtlas(const crash_outfit *outfit) {
  int i;

  for (i=0;i<TEX_OUTFIT_ATLAS_COUNT;i++) {
    if (outfit_atlases[i].outfit == outfit) { return &outfit_atlases[i]; }
  }
  for (i=0;i<TEX_OUTFIT_ATLAS_COUNT;i++) {
    if (!outfit_atlases[i].outfit) {
      outfit_atlases[i].outfit = outfit;
      return &outfit_atlases[i];
    }
  }
  return 0;
}

static int TextureInOutfitAtlas(tex_outfit_atlas *atlas, texinfo *texinfo) {
  int i;

  for (i=0;i<atlas->region_count;i++) {
    if (TexturesShareRegion(&atlas->regions[i], texinfo)) { return 1; }
  }
  return 0;
}

static void TextureCopyToOutfitAtlas(tex_outfit_atlas *atlas, tpage *page, texinfo *texinfo, rect2 rect) {
  uint16_t *palette, recolored_palette[TEX_PALETTE_SIZE];
  dim2 dim;
  int i;

  palette = &((uint16_t*)page)[(texinfo->clut_x + (texinfo->clut_y*TEX_PAGE_ROW_PALETTES))*TEX_PALETTE_SIZE];
  for (i=0;i<TEX_PALETTE_SIZE;i++)
    recolored_palette[i] = OutfitRecolorPixel(palette[i], atlas->outfit);
  dim.w = TEX_OUTFIT_ATLAS_WIDTH;
  dim.h = TEX_OUTFIT_ATLAS_HEIGHT;
  TextureCopy((uint8_t*)page, (uint8_t*)atlas->data, &dim, &dim, &rect, &rect.loc,
    recolored_palette, 2 /* a palette given */, 0 /* 16-colour */, texinfo->semi_trans);
  TextureChanged(&atlas->changed, atlas->invalid, rect);
  atlas->invalid = 1;
}

/**
* TextureLoad, for a player drawn in outfit's colours. falls back to TextureLoad
* for a texture that isn't 16-colour, or when there's no room left for it
*/
int TextureLoadForOutfit(texinfo *texinfo, fvec(*uvs)[4], const crash_outfit *outfit) {
  tex_outfit_atlas *atlas;
  tpage *page;
  rect2 rect;
  int i;

  page = TexturePage((entry_ref*)&texinfo->tpage);
  if (!page || texinfo->color_mode != 0) { return TextureLoad(texinfo, uvs); }
  atlas = TextureOutfitAtlas(outfit);
  if (!atlas) { return TextureLoad(texinfo, uvs); }
  if (atlas->tpage != page->eid) { /* another page's textures would be copied over these */
    atlas->tpage = page->eid;
    atlas->region_count = 0;
  }
  rect = TextureRegion(texinfo, uvs);
  if (!TextureInOutfitAtlas(atlas, texinfo)) {
    if (atlas->region_count == TEX_OUTFIT_ATLAS_REGIONS) { return TextureLoad(texinfo, uvs); }
    TextureCopyToOutfitAtlas(atlas, page, texinfo, rect);
    atlas->regions[atlas->region_count++] = *texinfo;
  }
  for (i=0;i<4;i++) {
    (*uvs)[i].x /= TEX_OUTFIT_ATLAS_WIDTH;
    (*uvs)[i].y /= TEX_OUTFIT_ATLAS_HEIGHT;
  }
  return atlas->texid;
}

/**
* returns the id of the atlas
* which contains the texture referenced by the given texinfo
* and the uv coordinates of the texture within that atlas
*/
static int TextureLookup(texinfo *texinfo, fvec(*uvs)[4]) {
  tex_cache_entry *table, *entry;
  uint32_t hash;
  int i, idx;

  idx = TexturePageIdx((entry_ref*)&texinfo->tpage);
  if (idx == -1) { return -1; }
  hash = texinfo->color_mode<<12|texinfo->segment<<10
        |texinfo->offs_x<<5|texinfo->offs_y;
  table = cache.table[idx];
  for (i=hash;i<hash+TEX_CACHE_BUCKETSIZE;i++) {
    entry = &table[i%0x8000];
    if (!entry->valid) { return -1; }
    if (hash==entry->hash && texinfo->uv_idx==entry->texinfo.uv_idx) { break; }
  }
  if (i==hash+TEX_CACHE_BUCKETSIZE) { return -1; }
  for (i=0;i<4;i++)
    (*uvs)[i] = entry->uvs[i];
  return entry->texid;
}

/**
* creates a new texture for the given texinfo if one does not exist
*
* returns the id of the texture's parent atlas
* and the uv coordinates of the texture within that atlas
*/
int TextureLoad(texinfo *texinfo, fvec(*uvs)[4]) {
  int texid;

  texid = TextureLookup(texinfo, uvs);
  if (texid != -1) return texid;
  texid = TextureNew(texinfo, uvs);
  return texid;
}

/*
 * the page's pixels were changed (a save's icon put in it), so its
 * textures are forgotten, to be made again from the page when next drawn
 */
void TexturePageChanged(eid_t eid) {
  int idx;

  idx = TexturePageIdx((entry_ref*)&eid);
  if (idx == -1) { return; }
  memset(cache.table[idx], 0, sizeof(cache.table[idx]));
  texture_generation++;
  TexturesForgetOutfits();
}

/**
* loads a global texture page which persists between game states
*
* this page will be chosen over ones which are dynamically loaded/unloaded
* by the game
*/
/*
int TexturePageGlobal(tpage *tpage) {
  int idx;

  idx = cache.global_count++;
  cache.global_eids[idx] = tpage->eid;
  cache.global_tpages[idx] = tpage;
  return idx;
}
*/
