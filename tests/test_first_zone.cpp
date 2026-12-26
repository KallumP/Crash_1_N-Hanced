#include "utest.h"
#include "pc/first_zone.h"

static entry here, there;

UTEST(first_zone, it_lasts_while_the_zone_stays_the_same) {
  ASSERT_EQ(1, FirstZoneLasts(1, &here, &here));
}

UTEST(first_zone, it_ends_when_the_zone_changes) {
  ASSERT_EQ(0, FirstZoneLasts(1, &here, &there));
}

UTEST(first_zone, a_later_zone_isnt_the_first_while_it_stays_the_same) {
  ASSERT_EQ(0, FirstZoneLasts(0, &here, &here));
}

UTEST(first_zone, a_later_zone_isnt_the_first_when_the_zone_changes) {
  ASSERT_EQ(0, FirstZoneLasts(0, &here, &there));
}
