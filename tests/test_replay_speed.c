#include <SDL2/SDL.h>
#include "utest.h"
#include "pc/replay_speed.h"

static void ExpectSpeed(int *utest_result, SDL_Scancode key, uint32_t expected) {
  uint32_t speed;

  speed = 99;
  EXPECT_TRUE(ReplaySpeedKey(key, &speed));
  EXPECT_EQ(expected, speed);
}

UTEST(replay_speed, the_1_key_is_normal_speed) {
  ExpectSpeed(utest_result, SDL_SCANCODE_1, 1);
}

UTEST(replay_speed, the_9_key_is_9_times_normal_speed) {
  ExpectSpeed(utest_result, SDL_SCANCODE_9, 9);
}

UTEST(replay_speed, the_5_key_is_5_times_normal_speed) {
  ExpectSpeed(utest_result, SDL_SCANCODE_5, 5);
}

UTEST(replay_speed, the_0_key_is_as_fast_as_possible) {
  ExpectSpeed(utest_result, SDL_SCANCODE_0, 0);
}

UTEST(replay_speed, the_number_pads_7_key_is_7_times_normal_speed) {
  ExpectSpeed(utest_result, SDL_SCANCODE_KP_7, 7);
}

UTEST(replay_speed, the_number_pads_0_key_is_as_fast_as_possible) {
  ExpectSpeed(utest_result, SDL_SCANCODE_KP_0, 0);
}
