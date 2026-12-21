#include <string.h>
#include "pc/object_pool.h"

void ObjectPoolFillUnwritten(void *pool, size_t bytes) {
  memset(pool, OBJECT_POOL_UNWRITTEN_BYTE, bytes);
}
