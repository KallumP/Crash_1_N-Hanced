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

static void Put32(uint8_t *at, uint32_t value) {
  Put16(at, value & 0xFFFF);
  Put16(at + 2, value >> 16);
}

static void Start(void) {
  memset(nsf, 0, sizeof(nsf));
  nsf_size = 0;
}

/* a chunk as it is: its magic, then fill */
static void PlainChunk(uint8_t fill) {
  memset(&nsf[nsf_size], fill, PAGE_SIZE);
  Put16(&nsf[nsf_size], SEQUEL_CHUNK_MAGIC);
  nsf_size += PAGE_SIZE;
}

/*
 * a compressed chunk: its header, the stream that decompresses to length bytes, skip bytes skipped, then the page's
 * other bytes as they are (each tail_fill)
 */
static void CompressedChunk(const uint8_t *stream, size_t stream_size, uint32_t length, uint32_t skip,
  uint8_t tail_fill) {
  uint8_t *at;
  size_t tail;

  tail = length < PAGE_SIZE ? PAGE_SIZE - length : 0;
  at = &nsf[nsf_size];
  Put16(at, SEQUEL_COMPRESSED_CHUNK_MAGIC);
  Put16(at + 2, 0);
  Put32(at + 4, length);
  Put32(at + 8, skip);
  memcpy(at + 12, stream, stream_size);
  memset(at + 12 + stream_size, 0xEE, skip);
  memset(at + 12 + stream_size + skip, tail_fill, tail);
  nsf_size += 12 + stream_size + skip + tail;
}

/* a repeat of span bytes from seek back: span 3 to 9, or 64 */
static void Repeat(uint8_t *at, int seek, int span) {
  int code;

  code = span == 64 ? 7 : span - 3;
  at[0] = 0x80 | (seek >> 5);
  at[1] = ((seek & 0x1F) << 3) | code;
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

UTEST(sequel_level, a_compressed_chunks_literal_bytes_are_copied) {
  uint8_t stream[] = { 4, 0x34, 0x12, 'a', 'b' };
  uint8_t *pages;
  size_t size;

  Start();
  CompressedChunk(stream, sizeof(stream), 4, 0, 0);
  pages = Read(&size);
  ASSERT_TRUE(pages != 0);
  ASSERT_EQ(0, memcmp(pages, "\x34\x12" "ab", 4));
  free(pages);
}

UTEST(sequel_level, a_repeat_copies_bytes_from_before) {
  uint8_t stream[7] = { 4, 0x34, 0x12, 'a', 'b' };
  uint8_t *pages;
  size_t size;

  Start();
  Repeat(&stream[5], 2, 3);
  CompressedChunk(stream, sizeof(stream), 7, 0, 0);
  pages = Read(&size);
  ASSERT_TRUE(pages != 0);
  ASSERT_EQ(0, memcmp(pages, "\x34\x12" "abab" "a", 7));
  free(pages);
}

UTEST(sequel_level, a_repeat_of_code_seven_copies_sixty_four_bytes) {
  uint8_t stream[6] = { 3, 0x34, 0x12, 'z' };
  uint8_t *pages;
  size_t size;
  int i;

  Start();
  Repeat(&stream[4], 1, 64);
  CompressedChunk(stream, sizeof(stream), 67, 0, 0);
  pages = Read(&size);
  ASSERT_TRUE(pages != 0);
  for (i=2;i<67;i++)
    ASSERT_EQ((uint8_t)'z', pages[i]);
  ASSERT_EQ(0, pages[67]);
  free(pages);
}

UTEST(sequel_level, a_repeat_reaches_back_up_to_its_seek_of_thirteen_bits) {
  static uint8_t stream[4 + 300];
  uint8_t *pages;
  size_t size;

  Start();
  stream[0] = 2; stream[1] = 0x34; stream[2] = 0x12; /* then runs of 100, 100 and 98 literal bytes */
  stream[3] = 100; memset(&stream[4], 'p', 100);
  stream[104] = 100; memset(&stream[105], 'q', 100);
  stream[205] = 98; memset(&stream[206], 'r', 98);
  Repeat(&stream[304], 297, 3); /* from 300 bytes out, 297 back is a p */
  CompressedChunk(stream, 306, 2 + 100 + 100 + 98 + 3, 0, 0);
  pages = Read(&size);
  ASSERT_TRUE(pages != 0);
  ASSERT_EQ((uint8_t)'p', pages[300]);
  free(pages);
}

UTEST(sequel_level, the_rest_of_a_compressed_page_follows_its_skip_as_it_is) {
  uint8_t stream[] = { 2, 0x34, 0x12 };
  uint8_t *pages;
  size_t size;

  Start();
  CompressedChunk(stream, sizeof(stream), 2, 5, 0x77);
  pages = Read(&size);
  ASSERT_TRUE(pages != 0);
  ASSERT_EQ(0x77, pages[2]);
  ASSERT_EQ(0x77, pages[PAGE_SIZE - 1]);
  free(pages);
}

UTEST(sequel_level, a_compressed_chunk_is_a_plain_page_once_decompressed) {
  uint8_t stream[] = { 2, 0x34, 0x12 };
  uint8_t *pages;
  size_t size;

  Start();
  CompressedChunk(stream, sizeof(stream), 2, 0, 0);
  pages = Read(&size);
  ASSERT_TRUE(pages != 0);
  ASSERT_EQ(MAGIC_PAGE, ((page*)pages)->magic);
  free(pages);
}

UTEST(sequel_level, chunks_follow_one_another) {
  uint8_t stream[] = { 2, 0x34, 0x12 };
  uint8_t *pages;
  size_t size;

  Start();
  CompressedChunk(stream, sizeof(stream), 2, 3, 0x11);
  PlainChunk(0x22);
  pages = Read(&size);
  ASSERT_TRUE(pages != 0);
  ASSERT_EQ((size_t)2*PAGE_SIZE, size);
  ASSERT_EQ(0x22, pages[PAGE_SIZE + 2]);
  free(pages);
}

UTEST(sequel_level, a_repeat_from_before_the_page_isnt_read) {
  uint8_t stream[5] = { 2, 0x34, 0x12 };
  size_t size;

  Start();
  Repeat(&stream[3], 3, 3);
  CompressedChunk(stream, sizeof(stream), 5, 0, 0);
  ASSERT_TRUE(Read(&size) == 0);
}

static uint8_t long_stream[4096];

/* 2 bytes, then repeats of the byte before until there are bytes of them; the stream's size */
static size_t RepeatedTo(size_t bytes) {
  size_t at, left;
  int span;

  long_stream[0] = 2; long_stream[1] = 0x34; long_stream[2] = 0x12;
  for (at=3, left=bytes-2;left>0;at+=2, left-=span) {
    if (left >= 67 || left == 64) { span = 64; }
    else if (left >= 13) { span = 9; }
    else if (left >= 10) { span = 5; }
    else { span = (int)left; }
    Repeat(&long_stream[at], 1, span);
  }
  return at;
}

UTEST(sequel_level, a_repeat_past_the_page_isnt_read) {
  size_t size, at;

  Start();
  at = RepeatedTo(PAGE_SIZE - 2);
  Repeat(&long_stream[at], 1, 3);
  CompressedChunk(long_stream, at + 2, PAGE_SIZE, 0, 0);
  ASSERT_TRUE(Read(&size) == 0);
}

UTEST(sequel_level, a_repeat_ending_at_the_pages_end_is_read) {
  uint8_t *pages;
  size_t size, at;

  Start();
  at = RepeatedTo(PAGE_SIZE - 3);
  Repeat(&long_stream[at], 1, 3);
  CompressedChunk(long_stream, at + 2, PAGE_SIZE, 0, 0);
  pages = Read(&size);
  ASSERT_TRUE(pages != 0);
  free(pages);
}

UTEST(sequel_level, literal_bytes_past_the_page_arent_read) {
  size_t size, at;

  Start();
  at = RepeatedTo(PAGE_SIZE - 1);
  long_stream[at] = 2;
  CompressedChunk(long_stream, at + 3, PAGE_SIZE, 0, 0);
  ASSERT_TRUE(Read(&size) == 0);
}

UTEST(sequel_level, a_repeat_from_no_way_back_isnt_read) {
  uint8_t stream[5] = { 2, 0x34, 0x12 };
  size_t size;

  Start();
  Repeat(&stream[3], 0, 3);
  CompressedChunk(stream, sizeof(stream), 5, 0, 0);
  ASSERT_TRUE(Read(&size) == 0);
}

UTEST(sequel_level, a_repeat_reaches_back_to_the_pages_first_byte) {
  uint8_t stream[5] = { 2, 0x34, 0x12 };
  uint8_t *pages;
  size_t size;

  Start();
  Repeat(&stream[3], 2, 3);
  CompressedChunk(stream, sizeof(stream), 5, 0, 0);
  pages = Read(&size);
  ASSERT_TRUE(pages != 0);
  ASSERT_EQ(0x34, pages[4]);
  free(pages);
}

UTEST(sequel_level, a_compressed_length_longer_than_a_page_isnt_read) {
  uint8_t stream[] = { 2, 0x34, 0x12 };
  size_t size;

  Start();
  CompressedChunk(stream, sizeof(stream), 2, 0, 0);
  Put32(&nsf[4], PAGE_SIZE + 1);
  ASSERT_TRUE(Read(&size) == 0);
}

UTEST(sequel_level, a_chunk_cut_short_isnt_read) {
  size_t size;

  Start();
  PlainChunk(0);
  nsf_size -= 1;
  ASSERT_TRUE(Read(&size) == 0);
}

UTEST(sequel_level, a_compressed_chunk_cut_short_isnt_read) {
  uint8_t stream[] = { 4, 0x34, 0x12, 'a', 'b' };
  size_t size;

  Start();
  CompressedChunk(stream, sizeof(stream), 4, 0, 0);
  nsf_size = 12 + 3;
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
