#include "utest.h"
#include "pc/gfx/ripple.h"

UTEST(ripple, a_zone_with_rippling_water_ripples) {
  ASSERT_TRUE(RippleIsZonesEffect(ZONE_FLAG_HAS_WATER | ZONE_FLAG_RIPPLE));
}

UTEST(ripple, a_zone_without_the_ripple_doesnt) {
  ASSERT_FALSE(RippleIsZonesEffect(ZONE_FLAG_HAS_WATER));
}

UTEST(ripple, a_foggy_zone_has_its_fog_and_no_ripple) {
  ASSERT_FALSE(RippleIsZonesEffect(ZONE_FLAG_RIPPLE | ZONE_FLAG_FOG));
}

UTEST(ripple, a_dark_zone_has_its_dark_and_no_ripple) {
  ASSERT_FALSE(RippleIsZonesEffect(ZONE_FLAG_RIPPLE | ZONE_FLAG_DARK2));
}
