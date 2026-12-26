#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "borrow.h"

size_t BorrowPageBytes(const page *pg) {
  (void)pg;
  return PAGE_SIZE;
}

/* the page at *at, *at moved past it; 0 once the pages end */
page *BorrowNextPage(uint8_t *pages, size_t size, size_t *at) {
  page *pg;

  if (*at > size || size - *at < PAGE_SIZE) { return 0; }
  pg = (page*)&pages[*at];
  *at += PAGE_SIZE;
  return pg;
}

int BorrowIsEntryPage(const page *pg) {
  return pg->magic == MAGIC_PAGE && pg->type != TEXTURE_PAGE_TYPE;
}

/* its offsets table and each item, in order, in the room after its start */
int BorrowItemsFit(const entry *en, size_t room) {
  int i;

  if (en->item_count < 0 || room < sizeof(entry) + ((size_t)en->item_count + 1) * sizeof(uint32_t)) { return 0; }
  for (i=0;i<en->item_count;i++) {
    if (en->item_offsets[i] > en->item_offsets[i + 1]) { return 0; }
  }
  return en->item_offsets[en->item_count] <= room;
}

/* the page's entry idx, if its first needed bytes are in its page; 0 if not */
entry *BorrowPageEntry(const page *pg, uint32_t idx, size_t needed) {
  size_t offset;

  if (idx >= pg->entry_count || idx >= PAGE_ENTRIES_MAX) { return 0; }
  offset = pg->entry_offsets[idx];
  if (needed > PAGE_SIZE || offset > PAGE_SIZE - needed) { return 0; }
  return (entry*)((uint8_t*)pg + offset);
}

static entry *PageEntry(page *pg, eid_t eid) {
  entry *en;
  uint32_t i;

  for (i=0;i<pg->entry_count && i<PAGE_ENTRIES_MAX;i++) {
    en = BorrowPageEntry(pg, i, sizeof(entry));
    if (en && en->eid == eid) { return en; }
  }
  return 0;
}

entry *BorrowFindEntry(uint8_t *pages, size_t size, eid_t eid) {
  entry *en;
  page *pg;
  size_t at;

  for (at=0;(pg = BorrowNextPage(pages, size, &at));) {
    if (BorrowIsEntryPage(pg) && (en = PageEntry(pg, eid))) { return en; }
  }
  return 0;
}

static size_t EntrySize(entry *en) {
  return en->item_offsets[en->item_count];
}

entry *BorrowCopyEntry(entry *en) {
  entry *copy;

  copy = (entry*)malloc(EntrySize(en));
  if (copy)
    memcpy(copy, en, EntrySize(en));
  return copy;
}

entry *BorrowEntry(uint8_t *pages, size_t size, eid_t eid) {
  entry *found;
  uint8_t *end;

  found = BorrowFindEntry(pages, size, eid);
  if (!found || found->item_count <= 0 || found->item_count >= ENTRY_ITEMS_MAX) { return 0; }
  end = pages + size;
  if ((uint8_t*)&found->item_offsets[found->item_count + 1] > end) { return 0; }
  if ((uint8_t*)found + EntrySize(found) > end) { return 0; }
  return BorrowCopyEntry(found);
}

void BorrowItemsToPointers(entry *en) {
  int i;

  for (i=0;i<en->item_count;i++)
    en->items[i] = (uint8_t*)en + en->item_offsets[i];
}

tpage *BorrowFindTexturePage(uint8_t *pages, size_t size, eid_t eid) {
  tpage *tp;
  size_t at;

  for (at=0;at+PAGE_SIZE<=size;at+=PAGE_SIZE) {
    tp = (tpage*)&pages[at];
    if (tp->magic == MAGIC_PAGE && tp->type == TEXTURE_PAGE_TYPE && tp->eid == eid) { return tp; }
  }
  return 0;
}

static int LowestFreeSlot(page_struct *slots, int count) {
  int i;

  for (i=0;i<count;i++) {
    if (slots[i].state == BORROW_TEXTURE_SLOT_FREE) { return i; }
  }
  return -1;
}

/* the slot it's put in, found through pte as the level's own pages are through theirs; -1 if none is free */
int BorrowTextureSlot(page_struct *slots, int count, tpage *tp, nsd_pte *pte) {
  int idx;

  idx = LowestFreeSlot(slots, count);
  if (idx < 0) { return -1; }
  pte->entry_ptr = (entry*)tp;
  pte->eid = tp->eid;
  slots[idx].state = BORROW_TEXTURE_SLOT_STATE;
  slots[idx].eid = tp->eid;
  slots[idx].page_ptr = (page*)tp;
  slots[idx].pte = pte;
  return idx;
}

int BorrowedSlotOf(page_struct *slots, int count, eid_t eid) {
  int i;

  for (i=0;i<count;i++) {
    if (slots[i].state == BORROW_TEXTURE_SLOT_STATE && slots[i].eid == eid) { return i; }
  }
  return -1;
}

static uint8_t *ReadFile(const char *filename, long offset, size_t *size) {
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

static long PagesOffset(const char *nsd_name) {
  uint8_t *data;
  size_t size;
  long offset;

  data = ReadFile(nsd_name, 0, &size);
  if (!data) { return -1; }
  offset = size < sizeof(nsd) ? -1 : (long)((nsd*)data)->pages_offset * SECTOR_SIZE;
  free(data);
  return offset;
}

/* a level's uncompressed pages, from its nsd and nsf files; 0 if they can't be read */
uint8_t *BorrowReadLevelPages(const char *nsd_name, const char *nsf_name, size_t *size) {
  long offset;

  offset = PagesOffset(nsd_name);
  if (offset < 0) { return 0; }
  return ReadFile(nsf_name, offset, size);
}
