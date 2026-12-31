#include "utest.h"
#include "pc/bonus_return.h"
#include "test_gool_object.h"

static const vec saved_spot = { 0, 42496, 0 };
static const vec token_spot = { 2303744, 1075200, 19813632 };

UTEST(bonus_return, the_token_counters_save_puts_crash_back_at_the_token) {
  vec spot;

  MakeObject(TOKEN_COUNTER_EXEC_EID, 0);
  spot = BonusReturnSpot(&obj, saved_spot, token_spot);
  ASSERT_EQ(token_spot.x, spot.x);
  ASSERT_EQ(token_spot.y, spot.y);
  ASSERT_EQ(token_spot.z, spot.z);
}

UTEST(bonus_return, crashs_own_save_keeps_its_spot) {
  vec spot;

  MakeObject(GOOL_CRASH_EXEC_EID, 0);
  spot = BonusReturnSpot(&obj, saved_spot, token_spot);
  ASSERT_EQ(saved_spot.x, spot.x);
  ASSERT_EQ(saved_spot.y, spot.y);
  ASSERT_EQ(saved_spot.z, spot.z);
}
