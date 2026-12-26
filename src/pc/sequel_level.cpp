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

int SequelFrameGroup(uint8_t *pages, size_t size, int game, eid_t anim, sequel_frame_group *group) {
  (void)pages; (void)size; (void)game; (void)anim; (void)group;
  return 0;
}

int SequelFrameGroups(uint8_t *pages, size_t size, int game, sequel_frame_group *groups, int most) {
  (void)pages; (void)size; (void)game; (void)groups; (void)most;
  return 0;
}
