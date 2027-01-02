#ifndef _PC_BORROW_H_
#define _PC_BORROW_H_

/*
 * entries borrowed from another level's files: a level's pages are read
 * whole, an entry found in them by name and copied out, its items offsets
 * from its start until they're turned to pointers, as the game's own are once
 * their page loads
 */
#include "common.h"
#include "ns.h"

#ifdef __cplusplus
extern "C" {
#endif

/* a page of the pc's own, holding an entry longer than a page (a converted crash 2 or 3 animation): it takes the
   room of as many pages as its pgid gives */
#define BORROW_LONG_PAGE_TYPE 0x100
#define BORROW_LONG_ENTRY_ITEMS_MAX 1024 /* items an entry of a long page can have (a converted animation's frames) */

extern size_t BorrowPageBytes(const page *pg);
extern page *BorrowNextPage(uint8_t *pages, size_t size, size_t *at);
extern int BorrowIsEntryPage(const page *pg);
extern int BorrowItemsFit(const entry *en, size_t room);
extern entry *BorrowPageEntry(const page *pg, uint32_t idx, size_t needed);
extern entry *BorrowFindEntry(uint8_t *pages, size_t size, eid_t eid);
extern entry *BorrowEntry(uint8_t *pages, size_t size, eid_t eid);
extern entry *BorrowCopyEntry(entry *en);
extern void BorrowItemsToPointers(entry *en);
extern tpage *BorrowFindTexturePage(uint8_t *pages, size_t size, eid_t eid);

/*
 * a borrowed texture page goes in a free slot (state 1), or else one left over from an earlier level (21), in a
 * state of its own: the game's slot allocator takes only free (1) or loaded (20, 21) slots, and each level load
 * frees any other. the lowest slot is taken, as the allocator takes the highest
 */
#define BORROW_TEXTURE_SLOT_FREE  1
#define BORROW_TEXTURE_SLOT_LEFT_OVER 21 /* an earlier level's page, which this one hasn't */
#define BORROW_TEXTURE_SLOT_STATE 22

extern int BorrowTextureSlot(page_struct *slots, int count, tpage *tp, nsd_pte *pte);
extern int BorrowedSlotOf(page_struct *slots, int count, eid_t eid);

extern uint8_t *BorrowLevelPages(uint32_t lid, size_t *size);
extern uint8_t *BorrowReadLevelPages(const char *nsd_name, const char *nsf_name, size_t *size);

#ifdef __cplusplus
}
#endif

#endif /* _PC_BORROW_H_ */
