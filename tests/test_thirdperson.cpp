#include "utest.h"
#include "pc/thirdperson.h"

#define OFF 0
#define ON  1

UTEST(thirdperson, is_on_with_its_setting_on_and_first_person_off) {
  ASSERT_TRUE(ThirdPersonIsOn(OFF, ON));
}

UTEST(thirdperson, is_off_with_first_person_on) {
  ASSERT_FALSE(ThirdPersonIsOn(ON, ON));
}

UTEST(thirdperson, is_off_with_its_setting_off) {
  ASSERT_FALSE(ThirdPersonIsOn(OFF, OFF));
}
