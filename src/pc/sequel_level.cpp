/*
 * a crash 2 or 3 level's pages. see sequel_level.h
 */
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include "sequel_level.h"
#include "sequel_model.h"
#include "standin_model.h"
#include "borrow.h"

#define COMPRESSED_HEADER_SIZE offsetof(page_compressed, data)
#define REPEAT_FLAG        0x80
#define REPEAT_SPAN_LONG   7  /* a span code for 64 bytes; any other is 3 more than its bytes */
#define REPEAT_LONG_BYTES  64
#define REPEAT_SHORTEST    3

/* a repeat: span bytes copied from seek back, the copy running on over what it writes */
static int Repeat(const uint8_t *code, uint8_t *out, size_t *pos) {
  size_t seek, span, i;

  seek = ((code[0] & ~REPEAT_FLAG) << 5) | (code[1] >> 3);
  span = code[1] & 7;
  span = span == REPEAT_SPAN_LONG ? REPEAT_LONG_BYTES : span + REPEAT_SHORTEST;
  if (seek > *pos || seek == 0 || *pos + span > PAGE_SIZE) { return 0; }
  for (i=0;i<span;i++)
    out[*pos + i] = out[*pos - seek + i];
  *pos += span;
  return 1;
}

/* the stream from at to end, decompressed to length bytes of out; how far it read, or 0 if it's broken */
static size_t Decompress(const uint8_t *at, const uint8_t *end, uint32_t length, uint8_t *out) {
  const uint8_t *start;
  size_t pos;

  start = at;
  pos = 0;
  while (pos < length) {
    if (at >= end) { return 0; }
    if (*at & REPEAT_FLAG) {
      if (end - at < 2 || !Repeat(at, out, &pos)) { return 0; }
      at += 2;
      continue;
    }
    if ((size_t)(end - at) < 1u + *at || pos + *at > PAGE_SIZE) { return 0; }
    memcpy(out + pos, at + 1, *at);
    pos += *at;
    at += 1 + *at;
  }
  return pos == length ? at - start : 0;
}

/* a compressed chunk at at into out: its stream, its skip, then the page's rest as it is; its size, or 0 */
static size_t CompressedChunk(const uint8_t *at, const uint8_t *end, uint8_t *out) {
  uint32_t length, skip;
  size_t streamed, size;

  if (end - at < COMPRESSED_HEADER_SIZE) { return 0; }
  length = SequelRead32(at, offsetof(page_compressed, length));
  skip = SequelRead32(at, offsetof(page_compressed, skip));
  if (length > PAGE_SIZE) { return 0; }
  streamed = Decompress(at + COMPRESSED_HEADER_SIZE, end, length, out);
  if (!streamed && length) { return 0; }
  size = COMPRESSED_HEADER_SIZE + streamed;
  if ((size_t)(end - at) < size + skip + (PAGE_SIZE - length)) { return 0; }
  memcpy(out + length, at + size + skip, PAGE_SIZE - length);
  return size + skip + (PAGE_SIZE - length);
}

/* the chunk at at into out; its size in the file, or 0 if it isn't a whole chunk */
static size_t Chunk(const uint8_t *at, const uint8_t *end, uint8_t *out) {
  if (end - at < 2) { return 0; }
  if (SequelRead16(at, 0) == MAGIC_COMPRESSED) { return CompressedChunk(at, end, out); }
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

#define GROUP_KIND_FRAMES 1
#define GROUP_KIND        0 /* where a group says its kind, then its frame count */
#define GROUP_FRAMES      2

/* where each game's group holds its fields: crash 2's names no model */
typedef struct {
  size_t size, interpolated, anim, model;
} group_layout;

static const group_layout crash_2_group = { 12, 8, 4, 0 };
static const group_layout crash_3_group = { 20, 4, 16, 12 };

static const group_layout *GroupLayout(int game) {
  return game == STANDIN_CRASH_3 ? &crash_3_group : &crash_2_group;
}

/* a group of the animation's at, read as the game's own */
static int GroupAt(const uint8_t *at, int game, eid_t anim, sequel_frame_group *group) {
  const group_layout *layout = GroupLayout(game);
  uint32_t interpolated;

  interpolated = (uint32_t)SequelRead32(at, layout->interpolated);
  if (SequelRead16(at, GROUP_KIND) != GROUP_KIND_FRAMES || (eid_t)SequelRead32(at, layout->anim) != anim) { return 0; }
  if (interpolated > 1) { return 0; }
  group->frame_count = SequelRead16(at, GROUP_FRAMES);
  group->interpolated = interpolated;
  group->model = layout->model ? (eid_t)SequelRead32(at, layout->model) : 0;
  return 1;
}

static int EntryGroup(const page *pg, const entry *en, int game, eid_t anim, sequel_frame_group *group) {
  uint32_t start, end, at, record;
  size_t room;

  if (en->type != SEQUEL_OBJECT_TYPE || en->item_count <= SEQUEL_FRAME_GROUPS_ITEM) { return 0; }
  start = en->item_offsets[SEQUEL_FRAME_GROUPS_ITEM];
  end = en->item_offsets[SEQUEL_FRAME_GROUPS_ITEM + 1];
  room = BorrowPageBytes(pg) - (size_t)((const uint8_t*)en - (const uint8_t*)pg);
  if (end < start || end > room) { return 0; }
  record = GroupLayout(game)->size;
  for (at=start;at+record<=end;at+=4)
    if (GroupAt((const uint8_t*)en + at, game, anim, group)) { return 1; }
  return 0;
}

static int PageGroup(const page *pg, int game, eid_t anim, sequel_frame_group *group) {
  const entry *en;
  uint32_t i;

  for (i=0;i<pg->entry_count && i<PAGE_ENTRIES_MAX;i++) {
    en = BorrowPageEntry(pg, i, sizeof(entry) + (SEQUEL_FRAME_GROUPS_ITEM + 2) * sizeof(uint32_t));
    if (en && EntryGroup(pg, en, game, anim, group)) { return 1; }
  }
  return 0;
}

/* crash 2's frames name their model */
static int Crash2Model(uint8_t *pages, size_t size, eid_t anim, sequel_frame_group *group) {
  entry *en;
  size_t room;

  en = BorrowFindEntry(pages, size, anim);
  if (!en) { return 0; }
  room = (size_t)(pages + size - (uint8_t*)en);
  if (en->item_count < 1 || room < sizeof(entry) + 2 * sizeof(uint32_t)) { return 0; }
  if (en->item_offsets[0] > en->item_offsets[1] || en->item_offsets[1] > room) { return 0; }
  group->model = SequelFrameModel((uint8_t*)en + en->item_offsets[0], en->item_offsets[1] - en->item_offsets[0]);
  return group->model != 0;
}

/* the group of anim's frames in its level's code: 0 if there's none */
int SequelFrameGroup(uint8_t *pages, size_t size, int game, eid_t anim, sequel_frame_group *group) {
  const page *pg;
  size_t at;

  for (at=0;(pg = BorrowNextPage(pages, size, &at));) {
    if (!BorrowIsEntryPage(pg)) { continue; }
    if (PageGroup(pg, game, anim, group)) {
      return game == STANDIN_CRASH_3 || Crash2Model(pages, size, anim, group);
    }
  }
  return 0;
}
