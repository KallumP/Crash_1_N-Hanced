#include "utest.h"
#include "pc/bonus_return.h"
#include "test_gool_object.h"

UTEST(bonus_return, the_token_counter_saves_for_a_bonus_round) {
  MakeObject(TOKEN_COUNTER_EXEC_EID, 0);
  ASSERT_TRUE(TokenCounterSaves(&obj));
}

UTEST(bonus_return, crash_spawning_is_not_the_token_counter_saving) {
  MakeObject(GOOL_CRASH_EXEC_EID, 0);
  ASSERT_FALSE(TokenCounterSaves(&obj));
}
