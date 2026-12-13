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

UTEST(replay_speed, without_a_replay_a_number_key_is_the_games) {
  uint32_t speed;

  ASSERT_EQ(REPLAY_KEY_FOR_GAME, ReplayKeyPress(0, SDL_SCANCODE_4, 0, &speed));
}

UTEST(replay_speed, while_a_replay_plays_a_number_key_sets_its_speed) {
  uint32_t speed;

  speed = 99;
  ASSERT_EQ(REPLAY_KEY_SETS_SPEED, ReplayKeyPress(1, SDL_SCANCODE_4, 0, &speed));
  ASSERT_EQ(4u, speed);
}

UTEST(replay_speed, while_a_replay_plays_a_held_number_key_sets_nothing_again) {
  uint32_t speed;

  ASSERT_EQ(REPLAY_KEY_HELD, ReplayKeyPress(1, SDL_SCANCODE_4, 1, &speed));
}

UTEST(replay_speed, while_a_replay_plays_a_letter_key_is_the_games) {
  uint32_t speed;

  ASSERT_EQ(REPLAY_KEY_FOR_GAME, ReplayKeyPress(1, SDL_SCANCODE_W, 0, &speed));
}

UTEST(replay_speed, a_speed_reads_as_how_many_times_normal) {
  char text[16];

  ReplaySpeedText(4, text, sizeof(text));
  ASSERT_STREQ("4x", text);
}

UTEST(replay_speed, the_largest_setting_reads_in_full) {
  char text[16];

  ReplaySpeedText(16, text, sizeof(text));
  ASSERT_STREQ("16x", text);
}

UTEST(replay_speed, as_fast_as_possible_reads_as_max) {
  char text[16];

  ReplaySpeedText(0, text, sizeof(text));
  ASSERT_STREQ("max", text);
}
