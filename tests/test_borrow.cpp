#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "utest.h"
#include "pc/borrow.h"

#define PAGES        2
#define TEXTURE_PAGE 1
#define ENTRY_PAGE   0

static uint8_t pages[PAGES * PAGE_SIZE];

static page *Page(int idx, int type) {
  page *pg;

  pg = reinterpret_cast<page*>(&pages[idx * PAGE_SIZE]);
  pg->magic = MAGIC_PAGE;
  pg->type = type;
  pg->entry_count = 0;
  return pg;
}

static entry *Entry(page *pg, uint32_t offset, const char *name) {
  entry *en;

  pg->entry_offsets[pg->entry_count++] = offset;
  en = reinterpret_cast<entry*>(reinterpret_cast<uint8_t*>(pg) + offset);
  en->magic = MAGIC_ENTRY;
  en->eid = NSStringToEID(name);
  return en;
}

/* two items: four bytes then eight */
static entry *ItemOffsets(entry *en) {
  en->item_count = 2;
  en->item_offsets[0] = sizeof(entry) + 3*sizeof(uint32_t);
  en->item_offsets[1] = en->item_offsets[0] + 4;
  en->item_offsets[2] = en->item_offsets[1] + 8;
  return en;
}

static entry *Items(entry *en) {
  ItemOffsets(en);
  memcpy(reinterpret_cast<uint8_t*>(en) + en->item_offsets[0], "abcd", 4);
  memcpy(reinterpret_cast<uint8_t*>(en) + en->item_offsets[1], "efghijkl", 8);
  return en;
}

static void Pages() {
  memset(pages, 0, sizeof(pages));
  Items(Entry(Page(0, ENTRY_PAGE), 0x100, "WiJuV"));
  Items(Entry(Page(1, ENTRY_PAGE), 0x400, "WiWaV"));
}

UTEST(borrow, an_entry_is_found_by_name_in_a_levels_pages) {
  Pages();
  ASSERT_EQ(static_cast<void*>(&pages[PAGE_SIZE + 0x400]),
    BorrowFindEntry(pages, sizeof(pages), NSStringToEID("WiWaV")));
}

UTEST(borrow, an_entry_not_in_the_pages_isnt_found) {
  Pages();
  ASSERT_TRUE(BorrowFindEntry(pages, sizeof(pages), NSStringToEID("WiK1V")) == 0);
}

UTEST(borrow, a_texture_page_holds_no_entries) {
  Pages();
  Page(1, TEXTURE_PAGE);
  ASSERT_TRUE(BorrowFindEntry(pages, sizeof(pages), NSStringToEID("WiWaV")) == 0);
}

UTEST(borrow, pages_cut_short_are_not_read_past) {
  Pages();
  ASSERT_TRUE(BorrowFindEntry(pages, PAGE_SIZE + 0x200, NSStringToEID("WiWaV")) == 0);
}

UTEST(borrow, a_borrowed_entry_is_a_copy_of_its_own) {
  entry *en;

  Pages();
  en = BorrowEntry(pages, sizeof(pages), NSStringToEID("WiWaV"));
  ASSERT_TRUE(en != 0);
  ASSERT_TRUE(reinterpret_cast<uint8_t*>(en) < pages || reinterpret_cast<uint8_t*>(en) >= pages + sizeof(pages));
  ASSERT_EQ(NSStringToEID("WiWaV"), en->eid);
  ASSERT_EQ(0, memcmp(&pages[PAGE_SIZE + 0x400], en, en->item_offsets[2]));
  free(en);
}

UTEST(borrow, a_borrowed_entrys_items_are_pointers_into_it_once_turned) {
  entry *en;

  Pages();
  en = BorrowEntry(pages, sizeof(pages), NSStringToEID("WiWaV"));
  ASSERT_TRUE(en != 0);
  BorrowItemsToPointers(en);
  ASSERT_EQ(0, memcmp(en->items[0], "abcd", 4));
  ASSERT_EQ(0, memcmp(en->items[1], "efghijkl", 8));
  free(en);
}

UTEST(borrow, an_entry_running_past_the_pages_isnt_borrowed) {
  Pages();
  ItemOffsets(Entry(Page(1, ENTRY_PAGE), PAGE_SIZE - sizeof(entry) - 4*sizeof(uint32_t), "WiK1V"));
  ASSERT_TRUE(BorrowEntry(pages, sizeof(pages), NSStringToEID("WiK1V")) == 0);
}

UTEST(borrow, an_entry_with_no_items_isnt_borrowed) {
  Pages();
  Entry(Page(1, ENTRY_PAGE), 0x800, "WiK1V");
  ASSERT_TRUE(BorrowEntry(pages, sizeof(pages), NSStringToEID("WiK1V")) == 0);
}

UTEST(borrow, an_entry_with_too_many_items_isnt_borrowed) {
  Pages();
  Items(Entry(Page(1, ENTRY_PAGE), 0x800, "WiK1V"))->item_count = ENTRY_ITEMS_MAX;
  ASSERT_TRUE(BorrowEntry(pages, sizeof(pages), NSStringToEID("WiK1V")) == 0);
}

UTEST(borrow, an_entry_whose_item_offsets_run_past_the_pages_isnt_borrowed) {
  entry *en;

  Pages();
  en = Entry(Page(1, ENTRY_PAGE), PAGE_SIZE - sizeof(entry), "WiK1V");
  en->item_count = 2;
  ASSERT_TRUE(BorrowEntry(pages, sizeof(pages), NSStringToEID("WiK1V")) == 0);
}

UTEST(borrow, an_entry_listed_past_its_page_isnt_found) {
  page *pg;

  Pages();
  pg = Page(1, ENTRY_PAGE);
  pg->entry_offsets[pg->entry_count++] = PAGE_SIZE - 4;
  ASSERT_TRUE(BorrowFindEntry(pages, sizeof(pages), NSStringToEID("WiK1V")) == 0);
}

#define LONG_PAGES 4
static uint8_t long_pages[LONG_PAGES * PAGE_SIZE];

/* a long page at idx, taking span pages' room, with an entry whose second item ends past its first page */
static page *LongPage(int idx, uint32_t span) {
  page *pg;
  entry *en;

  pg = reinterpret_cast<page*>(&long_pages[idx * PAGE_SIZE]);
  pg->magic = MAGIC_PAGE;
  pg->type = BORROW_LONG_PAGE_TYPE;
  pg->pgid = span;
  pg->entry_count = 0;
  en = Entry(pg, 0x20, "LongV");
  ItemOffsets(en);
  en->item_offsets[2] = PAGE_SIZE + 0x100;
  memset(reinterpret_cast<uint8_t*>(en) + en->item_offsets[1], 'x', en->item_offsets[2] - en->item_offsets[1]);
  return pg;
}

static page *LongPagesPage(int idx, int type) {
  page *pg;

  pg = reinterpret_cast<page*>(&long_pages[idx * PAGE_SIZE]);
  pg->magic = MAGIC_PAGE;
  pg->type = type;
  pg->entry_count = 0;
  return pg;
}

UTEST(borrow, a_long_page_takes_the_room_its_pgid_gives) {
  memset(long_pages, 0, sizeof(long_pages));
  ASSERT_EQ((size_t)2*PAGE_SIZE, BorrowPageBytes(LongPage(0, 2)));
}

UTEST(borrow, any_other_page_takes_a_pages_room) {
  memset(long_pages, 0, sizeof(long_pages));
  ASSERT_EQ((size_t)PAGE_SIZE, BorrowPageBytes(LongPagesPage(0, ENTRY_PAGE)));
}

UTEST(borrow, a_long_page_of_no_room_takes_a_pages_room) {
  memset(long_pages, 0, sizeof(long_pages));
  ASSERT_EQ((size_t)PAGE_SIZE, BorrowPageBytes(LongPage(0, 0)));
}

/* an offset that wraps past 32 bits, plus an entry's size, to a small number */
UTEST(borrow, an_entry_at_an_offset_wrapping_past_32_bits_isnt_found) {
  page *pg;

  memset(pages, 0, sizeof(pages));
  pg = Page(0, 0);
  pg->entry_count = 1;
  pg->entry_offsets[0] = 0xFFFFFFF8u;
  ASSERT_TRUE(BorrowPageEntry(pg, 0, sizeof(entry)) == 0);
}

/* 65536 pages' room is more than 32 bits can count */
UTEST(borrow, a_long_page_claiming_65536_pages_takes_a_pages_room) {
  memset(long_pages, 0, sizeof(long_pages));
  ASSERT_EQ((size_t)PAGE_SIZE, BorrowPageBytes(LongPage(0, 0x10000)));
}

UTEST(borrow, an_entry_longer_than_a_page_is_borrowed_whole_from_a_long_page) {
  entry *en;

  memset(long_pages, 0, sizeof(long_pages));
  LongPage(0, 2);
  en = BorrowEntry(long_pages, sizeof(long_pages), NSStringToEID("LongV"));
  ASSERT_TRUE(en != 0);
  ASSERT_EQ((uint8_t)'x', reinterpret_cast<uint8_t*>(en)[PAGE_SIZE + 0xFF]);
  free(en);
}

/* an entry of count items, each a word, in a long page as long as all of them */
static void LongPageOfItems(int count) {
  page *pg;
  entry *en;
  int i;

  memset(long_pages, 0, sizeof(long_pages));
  pg = LongPagesPage(0, BORROW_LONG_PAGE_TYPE);
  pg->pgid = LONG_PAGES;
  en = Entry(pg, 0x20, "LongV");
  en->item_count = count;
  for (i=0;i<=count;i++)
    en->item_offsets[i] = sizeof(entry) + (count + 1) * sizeof(uint32_t) + i * sizeof(uint32_t);
}

UTEST(borrow, an_entry_of_a_long_page_can_have_more_items_than_a_crash_1_entry) {
  entry *en;

  LongPageOfItems(ENTRY_ITEMS_MAX + 60);
  en = BorrowEntry(long_pages, sizeof(long_pages), NSStringToEID("LongV"));
  ASSERT_TRUE(en != 0);
  free(en);
}

UTEST(borrow, an_entry_of_a_long_page_with_too_many_items_isnt_borrowed) {
  LongPageOfItems(BORROW_LONG_ENTRY_ITEMS_MAX);
  ASSERT_TRUE(BorrowEntry(long_pages, sizeof(long_pages), NSStringToEID("LongV")) == 0);
}

UTEST(borrow, an_entry_after_a_long_page_is_found) {
  memset(long_pages, 0, sizeof(long_pages));
  LongPage(0, 2);
  Items(Entry(LongPagesPage(2, ENTRY_PAGE), 0x100, "WiWaV"));
  ASSERT_EQ(static_cast<void*>(&long_pages[2*PAGE_SIZE + 0x100]),
    BorrowFindEntry(long_pages, sizeof(long_pages), NSStringToEID("WiWaV")));
}

UTEST(borrow, what_a_long_page_holds_isnt_read_as_pages) {
  memset(long_pages, 0, sizeof(long_pages));
  LongPage(0, 3);
  Items(Entry(LongPagesPage(1, ENTRY_PAGE), 0x100, "WiWaV"));
  ASSERT_TRUE(BorrowFindEntry(long_pages, sizeof(long_pages), NSStringToEID("WiWaV")) == 0);
}

UTEST(borrow, a_texture_page_after_a_long_page_is_found) {
  tpage *tp;

  memset(long_pages, 0, sizeof(long_pages));
  LongPage(0, 3);
  tp = reinterpret_cast<tpage*>(LongPagesPage(3, TEXTURE_PAGE));
  tp->eid = NSStringToEID("WillT");
  ASSERT_EQ(tp, BorrowFindTexturePage(long_pages, sizeof(long_pages), NSStringToEID("WillT")));
}

UTEST(borrow, a_texture_page_inside_a_long_pages_room_isnt_found) {
  tpage *tp;

  memset(long_pages, 0, sizeof(long_pages));
  LongPage(0, 3);
  tp = reinterpret_cast<tpage*>(LongPagesPage(2, TEXTURE_PAGE));
  tp->eid = NSStringToEID("WillT");
  ASSERT_TRUE(BorrowFindTexturePage(long_pages, sizeof(long_pages), NSStringToEID("WillT")) == 0);
}

UTEST(borrow, an_entry_past_a_long_pages_first_page_is_found) {
  page *pg;

  memset(long_pages, 0, sizeof(long_pages));
  pg = LongPagesPage(0, BORROW_LONG_PAGE_TYPE);
  pg->pgid = 2;
  Items(Entry(pg, PAGE_SIZE + 0x20, "PastV"));
  ASSERT_EQ(static_cast<void*>(&long_pages[PAGE_SIZE + 0x20]),
    BorrowFindEntry(long_pages, sizeof(long_pages), NSStringToEID("PastV")));
}

UTEST(borrow, a_long_page_running_past_the_pages_isnt_read) {
  memset(long_pages, 0, sizeof(long_pages));
  LongPage(2, 3);
  ASSERT_TRUE(BorrowFindEntry(long_pages, sizeof(long_pages), NSStringToEID("LongV")) == 0);
}

#define LEVEL_NSD "build/test_borrow.nsd"
#define LEVEL_NSF "build/test_borrow.nsf"

/* a level whose pages start sectors sectors into its nsf, Pages() its pages */
static void LevelFiles(uint32_t sectors) {
  FILE *file;
  nsd *header;
  uint8_t *skipped;

  header = static_cast<nsd*>(calloc(1, sizeof(nsd)));
  header->pages_offset = sectors;
  file = fopen(LEVEL_NSD, "wb");
  fwrite(header, sizeof(nsd), 1, file);
  fclose(file);
  free(header);
  skipped = static_cast<uint8_t*>(calloc(sectors, SECTOR_SIZE));
  Pages();
  file = fopen(LEVEL_NSF, "wb");
  fwrite(skipped, SECTOR_SIZE, sectors, file);
  fwrite(pages, sizeof(pages), 1, file);
  fclose(file);
  free(skipped);
}

UTEST(borrow, a_levels_pages_are_read_from_the_sector_its_nsd_gives) {
  uint8_t *read;
  size_t size;

  LevelFiles(3);
  read = BorrowReadLevelPages(LEVEL_NSD, LEVEL_NSF, &size);
  ASSERT_TRUE(read != 0);
  ASSERT_EQ(sizeof(pages), size);
  ASSERT_EQ(0, memcmp(read, pages, sizeof(pages)));
  free(read);
}

static tpage *TexturePage(int idx, const char *name) {
  tpage *tp;

  tp = reinterpret_cast<tpage*>(Page(idx, TEXTURE_PAGE));
  tp->eid = NSStringToEID(name);
  return tp;
}

UTEST(borrow, a_texture_page_is_found_by_name_in_a_levels_pages) {
  Pages();
  TexturePage(1, "WillT");
  ASSERT_EQ(static_cast<void*>(&pages[PAGE_SIZE]), BorrowFindTexturePage(pages, sizeof(pages), NSStringToEID("WillT")));
}

UTEST(borrow, a_texture_page_not_in_the_pages_isnt_found) {
  Pages();
  TexturePage(1, "WillT");
  ASSERT_TRUE(BorrowFindTexturePage(pages, sizeof(pages), NSStringToEID("BA10T")) == 0);
}

UTEST(borrow, only_texture_pages_are_found_as_texture_pages) {
  Pages();
  /* an entry page whose pgid reads as the name */
  reinterpret_cast<tpage*>(&pages[PAGE_SIZE])->eid = NSStringToEID("WillT");
  ASSERT_TRUE(BorrowFindTexturePage(pages, sizeof(pages), NSStringToEID("WillT")) == 0);
}

UTEST(borrow, a_texture_page_cut_short_isnt_found) {
  Pages();
  TexturePage(1, "WillT");
  ASSERT_TRUE(BorrowFindTexturePage(pages, PAGE_SIZE + 0x200, NSStringToEID("WillT")) == 0);
}

#define SLOTS 4
#define SLOT_LOADED 20

static page_struct slots[SLOTS];
static nsd_pte borrowed_pte;
static tpage *will_page;

static void Slots(int free_slot) {
  int i;

  memset(slots, 0, sizeof(slots));
  memset(&borrowed_pte, 0, sizeof(borrowed_pte));
  for (i=0;i<SLOTS;i++) {
    slots[i].state = i == free_slot ? BORROW_TEXTURE_SLOT_FREE : SLOT_LOADED;
    slots[i].eid = NSStringToEID("BA10T");
  }
  Pages();
  will_page = TexturePage(1, "WillT");
}

UTEST(borrow, a_borrowed_texture_page_takes_a_free_slot) {
  Slots(2);
  ASSERT_EQ(2, BorrowTextureSlot(slots, SLOTS, will_page, &borrowed_pte));
  ASSERT_EQ(NSStringToEID("WillT"), slots[2].eid);
  ASSERT_EQ(static_cast<void*>(will_page), slots[2].page_ptr);
}

UTEST(borrow, a_borrowed_texture_page_takes_the_lowest_free_slot) {
  Slots(1);
  slots[3].state = BORROW_TEXTURE_SLOT_FREE;
  ASSERT_EQ(1, BorrowTextureSlot(slots, SLOTS, will_page, &borrowed_pte));
}

UTEST(borrow, a_borrowed_texture_page_takes_an_earlier_levels_slot_when_none_is_free) {
  Slots(-1);
  slots[2].state = BORROW_TEXTURE_SLOT_LEFT_OVER;
  ASSERT_EQ(2, BorrowTextureSlot(slots, SLOTS, will_page, &borrowed_pte));
  ASSERT_EQ(NSStringToEID("WillT"), slots[2].eid);
}

UTEST(borrow, a_borrowed_texture_page_takes_the_lowest_of_earlier_levels_slots) {
  Slots(-1);
  slots[1].state = BORROW_TEXTURE_SLOT_LEFT_OVER;
  slots[3].state = BORROW_TEXTURE_SLOT_LEFT_OVER;
  ASSERT_EQ(1, BorrowTextureSlot(slots, SLOTS, will_page, &borrowed_pte));
}

UTEST(borrow, a_borrowed_texture_page_takes_a_free_slot_before_an_earlier_levels) {
  Slots(2);
  slots[0].state = BORROW_TEXTURE_SLOT_LEFT_OVER;
  ASSERT_EQ(2, BorrowTextureSlot(slots, SLOTS, will_page, &borrowed_pte));
}

UTEST(borrow, a_borrowed_texture_page_takes_no_slot_in_use) {
  Slots(-1);
  ASSERT_EQ(-1, BorrowTextureSlot(slots, SLOTS, will_page, &borrowed_pte));
  ASSERT_EQ(NSStringToEID("BA10T"), slots[0].eid);
}

UTEST(borrow, a_borrowed_texture_slot_is_one_the_games_allocator_never_takes) {
  Slots(0);
  BorrowTextureSlot(slots, SLOTS, will_page, &borrowed_pte);
  ASSERT_EQ(BORROW_TEXTURE_SLOT_STATE, slots[0].state);
  ASSERT_NE(BORROW_TEXTURE_SLOT_FREE, slots[0].state);
  ASSERT_NE(20, slots[0].state);
  ASSERT_NE(21, slots[0].state);
}

UTEST(borrow, a_borrowed_texture_page_is_found_by_its_page_table_entry) {
  Slots(0);
  BorrowTextureSlot(slots, SLOTS, will_page, &borrowed_pte);
  ASSERT_EQ(NSStringToEID("WillT"), borrowed_pte.eid);
  ASSERT_EQ(static_cast<void*>(will_page), borrowed_pte.entry_ptr);
  ASSERT_EQ(&borrowed_pte, slots[0].pte);
}

UTEST(borrow, a_borrowed_slot_holding_a_page_is_found) {
  Slots(2);
  BorrowTextureSlot(slots, SLOTS, will_page, &borrowed_pte);
  ASSERT_EQ(2, BorrowedSlotOf(slots, SLOTS, NSStringToEID("WillT")));
}

UTEST(borrow, a_levels_own_slot_holding_a_page_isnt_a_borrowed_one) {
  Slots(-1);
  ASSERT_EQ(-1, BorrowedSlotOf(slots, SLOTS, NSStringToEID("BA10T")));
}
