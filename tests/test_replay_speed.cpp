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

UTEST(replay_speed, the_number_pads_1_key_is_normal_speed) {
  ExpectSpeed(utest_result, SDL_SCANCODE_KP_1, 1);
}

UTEST(replay_speed, the_number_pads_9_key_is_9_times_normal_speed) {
  ExpectSpeed(utest_result, SDL_SCANCODE_KP_9, 9);
}

UTEST(replay_speed, the_number_pads_0_key_is_as_fast_as_possible) {
  ExpectSpeed(utest_result, SDL_SCANCODE_KP_0, 0);
}

UTEST(replay_speed, a_letter_key_isnt_a_speed) {
  uint32_t speed;

  ASSERT_FALSE(ReplaySpeedKey(SDL_SCANCODE_W, &speed));
}

UTEST(replay_speed, a_key_that_isnt_a_speed_leaves_the_speed_as_it_was) {
  uint32_t speed;

  speed = 3;
  ReplaySpeedKey(SDL_SCANCODE_W, &speed);
  ASSERT_EQ(3u, speed);
}

UTEST(replay_speed, the_minus_key_beside_0_isnt_a_speed) {
  uint32_t speed;

  ASSERT_FALSE(ReplaySpeedKey(SDL_SCANCODE_MINUS, &speed));
}

UTEST(replay_speed, the_number_pads_period_beside_its_0_isnt_a_speed) {
  uint32_t speed;

  ASSERT_FALSE(ReplaySpeedKey(SDL_SCANCODE_KP_PERIOD, &speed));
}
