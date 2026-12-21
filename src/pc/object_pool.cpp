#include <string.h>
#include "pc/object_pool.h"

void ObjectPoolFillFresh(void *pool, size_t bytes) {
  memset(pool, OBJECT_POOL_FRESH_BYTE, bytes);
}
