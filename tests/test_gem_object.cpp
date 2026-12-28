#include "utest.h"
#include "pc/gem_object.h"

#define GEMS_EXEC_TYPE 58
#define CRATES_EXEC_TYPE 34

static int is_gems(uint32_t type) {
  gool_header exec = { 0 };

  exec.type = type;
  return ExecIsGems(&exec);
}

UTEST(gem_object, the_gems_code_is_a_gems) {
  ASSERT_TRUE(is_gems(GEMS_EXEC_TYPE));
}

UTEST(gem_object, the_crates_code_is_not_a_gems) {
  ASSERT_FALSE(is_gems(CRATES_EXEC_TYPE));
}
