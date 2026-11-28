/*
 * borrowing in the game: reading another level's files. see borrow.h
 */
#include <stdio.h>
#include <stdlib.h>
#include "borrow.h"

static uint8_t *ReadFile(char *filename, long offset, size_t *size) {
  FILE *file;
  uint8_t *data;
  long end;

  file = fopen(filename, "rb");
  if (!file) { return 0; }
  fseek(file, 0, SEEK_END);
  end = ftell(file);
  if (end <= offset) { fclose(file); return 0; }
  *size = end - offset;
  data = (uint8_t*)malloc(*size);
  if (data) {
    fseek(file, offset, SEEK_SET);
    if (fread(data, 1, *size, file) != *size) { free(data); data = 0; }
  }
  fclose(file);
  return data;
}

static long PagesOffset(uint32_t lid) {
  uint8_t *data;
  size_t size;
  long offset;

  data = ReadFile(NSGetFilename(0, lid), 0, &size);
  if (!data) { return -1; }
  offset = size < sizeof(nsd) ? -1 : (long)((nsd*)data)->pages_offset * SECTOR_SIZE;
  free(data);
  return offset;
}

/* the level's uncompressed pages, as the game loads them; 0 if they can't be read */
uint8_t *BorrowLevelPages(uint32_t lid, size_t *size) {
  long offset;

  offset = PagesOffset(lid);
  if (offset < 0) { return 0; }
  return ReadFile(NSGetFilename(1, lid), offset, size);
}
