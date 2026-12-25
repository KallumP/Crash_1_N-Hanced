#include <stdlib.h>
#include <string.h>
#include "utest.h"
#include "pc/sequel_level.h"

#define CHUNKS_MAX 3

static uint8_t nsf[CHUNKS_MAX * (PAGE_SIZE + 64)];
static size_t nsf_size;

static void Put16(uint8_t *at, uint16_t value) {
  at[0] = value & 0xFF;
  at[1] = value >> 8;
}

static void Start(void) {
  memset(nsf, 0, sizeof(nsf));
  nsf_size = 0;
}

/* a chunk as it is: its magic, then fill */
static void PlainChunk(uint8_t fill) {
  memset(&nsf[nsf_size], fill, PAGE_SIZE);
  Put16(&nsf[nsf_size], MAGIC_PAGE);
  nsf_size += PAGE_SIZE;
}

static uint8_t *Read(size_t *size) {
  return SequelLevelPages(nsf, nsf_size, size);
}

UTEST(sequel_level, a_plain_chunk_is_a_page_as_it_is) {
  uint8_t *pages;
  size_t size;

  Start();
  PlainChunk(0x5A);
  pages = Read(&size);
  ASSERT_TRUE(pages != 0);
  ASSERT_EQ((size_t)PAGE_SIZE, size);
  ASSERT_EQ(0, memcmp(pages, nsf, PAGE_SIZE));
  free(pages);
}

UTEST(sequel_level, a_chunk_cut_short_isnt_read) {
  size_t size;

  Start();
  PlainChunk(0);
  nsf_size -= 1;
  ASSERT_TRUE(Read(&size) == 0);
}

UTEST(sequel_level, a_chunk_of_another_magic_isnt_read) {
  size_t size;

  Start();
  PlainChunk(0);
  Put16(nsf, 0x4321);
  ASSERT_TRUE(Read(&size) == 0);
}

UTEST(sequel_level, a_file_of_no_chunks_isnt_read) {
  size_t size;

  Start();
  ASSERT_TRUE(Read(&size) == 0);
}
