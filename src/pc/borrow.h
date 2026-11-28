#ifndef _PC_BORROW_H_
#define _PC_BORROW_H_

#include "common.h"
#include "ns.h"

/*
 * entries borrowed from another level's files (pc): a level's pages are read
 * whole, an entry found in them by name and copied out, its items offsets
 * from its start until they're turned to pointers, as the game's own are once
 * their page loads
 */
extern entry *BorrowFindEntry(uint8_t *pages, size_t size, eid_t eid);
extern entry *BorrowEntry(uint8_t *pages, size_t size, eid_t eid);
extern entry *BorrowCopyEntry(entry *en);
extern void BorrowItemsToPointers(entry *en);
extern tpage *BorrowFindTexturePage(uint8_t *pages, size_t size, eid_t eid);

extern uint8_t *BorrowLevelPages(uint32_t lid, size_t *size);

#endif /* _PC_BORROW_H_ */
