#ifndef _PC_SEQUEL_LEVEL_H_
#define _PC_SEQUEL_LEVEL_H_

#include "common.h"
#include "ns.h"

/*
 * a crash 2 or 3 level's file (its .nsf), from the player's own disc: a run of chunks, each a page as crash 1's are
 * (entries, or a texture page), some compressed. its pages, decompressed, are searched as a crash 1 level's are
 * (BorrowFindEntry)
 */
#define SEQUEL_CHUNK_MAGIC            0x1234
#define SEQUEL_COMPRESSED_CHUNK_MAGIC 0x1235

extern uint8_t *SequelLevelPages(const uint8_t *nsf, size_t size, size_t *pages_size);

#endif /* _PC_SEQUEL_LEVEL_H_ */
