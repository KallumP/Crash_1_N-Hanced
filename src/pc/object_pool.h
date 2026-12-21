#ifndef _PC_OBJECT_POOL_H_
#define _PC_OBJECT_POOL_H_

#include <stddef.h>

/*
 * what a new object pool holds before any object writes it (pc). some scripts read an object's
 * memory before setting it, as koala kong's sparks do; a pool straight from malloc holds whatever
 * the heap left there, so a replay could take another path than its recording. filled with one
 * byte, it reads the same every time, and non-zero, as those scripts found it when recorded
 */
#define OBJECT_POOL_UNWRITTEN_BYTE 0xFF

extern void ObjectPoolFillUnwritten(void *pool, size_t bytes);

#endif /* _PC_OBJECT_POOL_H_ */
