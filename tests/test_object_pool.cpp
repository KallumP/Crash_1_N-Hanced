#include <stdint.h>
#include "utest.h"
#include "pc/object_pool.h"

UTEST(object_pool, a_new_pools_unwritten_memory_reads_non_zero) {
  uint32_t pool[4] = { 0 };
  ObjectPoolFillUnwritten(pool, sizeof(pool));
  ASSERT_NE(0u, pool[3]);
}
