#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "borrow.h"

#define LONG_PAGE_PAGES_MOST 0xFFFF /* any more and its room doesn't fit in 32 bits */

/* the room it takes in a level's pages */
size_t BorrowPageBytes(const page *pg) {
  if (pg->magic != MAGIC_PAGE || pg->type != BORROW_LONG_PAGE_TYPE) { return PAGE_SIZE; }
  if (pg->pgid == 0 || pg->pgid > LONG_PAGE_PAGES_MOST) { return PAGE_SIZE; }
  return (size_t)pg->pgid * PAGE_SIZE;
}

/* the page at *at, *at moved past it; 0 once the pages end, or one runs past them */
page *BorrowNextPage(uint8_t *pages, size_t size, size_t *at) {
  page *pg;
  size_t bytes;

  if (*at > size || size - *at < PAGE_SIZE) { return 0; }
  pg = reinterpret_cast<page*>(&pages[*at]);
  bytes = BorrowPageBytes(pg);
  if (bytes > size - *at) { return 0; }
  *at += bytes;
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

/* the page's entry idx, if its first needed bytes are in the page's room; 0 if not */
entry *BorrowPageEntry(const page *pg, uint32_t idx, size_t needed) {
  size_t offset, bytes;

  if (idx >= pg->entry_count || idx >= PAGE_ENTRIES_MAX) { return 0; }
  offset = pg->entry_offsets[idx];
  bytes = BorrowPageBytes(pg);
  if (needed > bytes || offset > bytes - needed) { return 0; }
  return reinterpret_cast<entry*>(reinterpret_cast<uint8_t*>(const_cast<page*>(pg)) + offset);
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

/* the entry, and the page it's in */
static entry *FindEntry(uint8_t *pages, size_t size, eid_t eid, page **in) {
  entry *en;
  page *pg;
  size_t at;

  for (at=0;(pg = BorrowNextPage(pages, size, &at));) {
    if (!BorrowIsEntryPage(pg) || !(en = PageEntry(pg, eid))) { continue; }
    *in = pg;
    return en;
  }
  return 0;
}

entry *BorrowFindEntry(uint8_t *pages, size_t size, eid_t eid) {
  page *in;

  return FindEntry(pages, size, eid, &in);
}

static size_t EntrySize(entry *en) {
  return en->item_offsets[en->item_count];
}

entry *BorrowCopyEntry(entry *en) {
  entry *copy;

  copy = static_cast<entry*>(malloc(EntrySize(en)));
  if (copy)
    memcpy(copy, en, EntrySize(en));
  return copy;
}

entry *BorrowEntry(uint8_t *pages, size_t size, eid_t eid) {
  entry *found;
  uint8_t *end;
  page *in;
  int most;

  found = FindEntry(pages, size, eid, &in);
  if (!found) { return 0; }
  most = in->type == BORROW_LONG_PAGE_TYPE ? BORROW_LONG_ENTRY_ITEMS_MAX : ENTRY_ITEMS_MAX;
  if (found->item_count <= 0 || found->item_count >= most) { return 0; }
  end = pages + size;
  if (reinterpret_cast<uint8_t*>(&found->item_offsets[found->item_count + 1]) > end) { return 0; }
  if (reinterpret_cast<uint8_t*>(found) + EntrySize(found) > end) { return 0; }
  return BorrowCopyEntry(found);
}

void BorrowItemsToPointers(entry *en) {
  int i;

  for (i=0;i<en->item_count;i++)
    en->items[i] = reinterpret_cast<uint8_t*>(en) + en->item_offsets[i];
}

tpage *BorrowFindTexturePage(uint8_t *pages, size_t size, eid_t eid) {
  tpage *tp;
  page *pg;
  size_t at;

  for (at=0;(pg = BorrowNextPage(pages, size, &at));) {
    tp = reinterpret_cast<tpage*>(pg);
    if (tp->magic == MAGIC_PAGE && tp->type == TEXTURE_PAGE_TYPE && tp->eid == eid) { return tp; }
  }
  return 0;
}

static int FirstSlotWithState(page_struct *slots, int count, int state) {
  int i;

  for (i=0;i<count;i++) {
    if (slots[i].state == state) { return i; }
  }
  return -1;
}

static int SlotToBorrow(page_struct *slots, int count) {
  int idx;

  idx = FirstSlotWithState(slots, count, BORROW_TEXTURE_SLOT_FREE);
  if (idx >= 0) { return idx; }
  return FirstSlotWithState(slots, count, BORROW_TEXTURE_SLOT_LEFT_OVER);
}

/* the slot it's put in, found through pte as the level's own pages are through theirs; -1 if the level uses them all */
int BorrowTextureSlot(page_struct *slots, int count, tpage *tp, nsd_pte *pte) {
  int idx;

  idx = SlotToBorrow(slots, count);
  if (idx < 0) { return -1; }
  pte->entry_ptr = reinterpret_cast<entry*>(tp);
  pte->eid = tp->eid;
  slots[idx].state = BORROW_TEXTURE_SLOT_STATE;
  slots[idx].eid = tp->eid;
  slots[idx].page_ptr = reinterpret_cast<page*>(tp);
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
  data = static_cast<uint8_t*>(malloc(*size));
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
  offset = size < sizeof(nsd) ? -1 : (long)reinterpret_cast<nsd*>(data)->pages_offset * SECTOR_SIZE;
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
