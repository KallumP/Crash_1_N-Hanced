#include <stdlib.h>
#include <string.h>
#include "borrow.h"

#define TEXTURE_PAGE_TYPE 1

static entry *PageEntry(page *pg, eid_t eid) {
  entry *en;
  uint32_t i, offset;

  for (i=0;i<pg->entry_count && i<PAGE_ENTRIES_MAX;i++) {
    offset = pg->entry_offsets[i];
    if (offset + sizeof(entry) > PAGE_SIZE) { continue; }
    en = (entry*)((uint8_t*)pg + offset);
    if (en->eid == eid) { return en; }
  }
  return 0;
}

entry *BorrowFindEntry(uint8_t *pages, size_t size, eid_t eid) {
  page *pg;
  entry *en;
  size_t at;

  for (at=0;at+PAGE_SIZE<=size;at+=PAGE_SIZE) {
    pg = (page*)&pages[at];
    if (pg->magic != MAGIC_PAGE || pg->type == TEXTURE_PAGE_TYPE) { continue; }
    if ((en = PageEntry(pg, eid))) { return en; }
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
  pte->entry = (entry*)tp;
  pte->eid = tp->eid;
  slots[idx].state = BORROW_TEXTURE_SLOT_STATE;
  slots[idx].eid = tp->eid;
  slots[idx].page = (page*)tp;
  slots[idx].pte = pte;
  return idx;
}
