#ifndef _PC_OBJECT_POOL_H_
#define _PC_OBJECT_POOL_H_

#include <stddef.h>

/* some scripts read memory before writing it, as koala kong's sparks do: malloc's leftovers would
   send a replay another way, and non-zero is what they found when recorded */
#define OBJECT_POOL_UNWRITTEN_BYTE 0xFF

extern void ObjectPoolFillUnwritten(void *pool, size_t bytes);

#endif /* _PC_OBJECT_POOL_H_ */
