#include <string.h>
#include <SDL2/SDL_scancode.h>
#include "utest.h"
#include "pc/pad.h"
#include "pc/gamepad.h"

/* key state normally filled in by src/pc/init.cpp, indexed by SDL scancode */
uint8_t keys[512];

/* SwPadRead's held buttons are its upper 16 bits */
#define HELD(buttons) ((uint32_t)(buttons) << 16)

static void press(SDL_Scancode code) {
  keys[code] = 1;
}

UTEST(pad, nothing_held_when_no_keys_pressed) {
  memset(keys, 0, sizeof(keys));
  GamepadReleaseAll();
  ASSERT_EQ(0u, SwPadRead(0));
}

UTEST(pad, space_presses_cross) {
  memset(keys, 0, sizeof(keys));
  press(SDL_SCANCODE_SPACE);
  ASSERT_EQ(HELD(PAD_CROSS), SwPadRead(0));
}

UTEST(pad, w_presses_up) {
  memset(keys, 0, sizeof(keys));
  press(SDL_SCANCODE_W);
  ASSERT_EQ(HELD(PAD_UP), SwPadRead(0));
}

UTEST(pad, held_buttons_combine) {
  memset(keys, 0, sizeof(keys));
  press(SDL_SCANCODE_SPACE);
  press(SDL_SCANCODE_A);
  press(SDL_SCANCODE_J);
  ASSERT_EQ(HELD(PAD_CROSS | PAD_LEFT | PAD_START), SwPadRead(0));
}

UTEST(pad, player_one_keys_dont_play_pad_two) {
  memset(keys, 0, sizeof(keys));
  press(SDL_SCANCODE_SPACE);
  ASSERT_EQ(0u, SwPadRead(1));
}

UTEST(pad, a_controller_button_presses_its_button) {
  memset(keys, 0, sizeof(keys));
  GamepadReleaseAll();
  GamepadSetButton(0, SDL_CONTROLLER_BUTTON_A, 1);
  ASSERT_EQ(HELD(PAD_CROSS), SwPadRead(0));
  GamepadReleaseAll();
}

UTEST(pad, keys_and_controller_buttons_combine) {
  memset(keys, 0, sizeof(keys));
  GamepadReleaseAll();
  press(SDL_SCANCODE_SPACE);
  GamepadSetButton(0, SDL_CONTROLLER_BUTTON_DPAD_LEFT, 1);
  ASSERT_EQ(HELD(PAD_CROSS | PAD_LEFT), SwPadRead(0));
  GamepadReleaseAll();
}

UTEST(pad, controller_one_doesnt_play_pad_two) {
  memset(keys, 0, sizeof(keys));
  GamepadReleaseAll();
  GamepadSetButton(0, SDL_CONTROLLER_BUTTON_A, 1);
  ASSERT_EQ(0u, SwPadRead(1));
  GamepadReleaseAll();
}

UTEST(pad, pad_two_reads_player_two_keys) {
  memset(keys, 0, sizeof(keys));
  GamepadReleaseAll();
  press(SDL_SCANCODE_KP_0);
  ASSERT_EQ((uint32_t)PAD_CROSS, SwPadRead(1));
}

UTEST(pad, pad_two_reads_controller_two) {
  memset(keys, 0, sizeof(keys));
  GamepadReleaseAll();
  GamepadSetButton(1, SDL_CONTROLLER_BUTTON_A, 1);
  ASSERT_EQ((uint32_t)PAD_CROSS, SwPadRead(1));
  GamepadReleaseAll();
}

UTEST(pad, controller_two_doesnt_play_pad_one) {
  memset(keys, 0, sizeof(keys));
  GamepadReleaseAll();
  GamepadSetButton(1, SDL_CONTROLLER_BUTTON_A, 1);
  ASSERT_EQ(0u, SwPadRead(0));
  GamepadReleaseAll();
}

UTEST(pad, player_two_keys_dont_play_pad_one) {
  memset(keys, 0, sizeof(keys));
  GamepadReleaseAll();
  press(SDL_SCANCODE_KP_0);
  ASSERT_EQ(0u, SwPadRead(0));
}

/* the mouse is shared by every test file, so it's let go even when a test fails */
struct pad_mouse { int unused; };

UTEST_F_SETUP(pad_mouse) {
  memset(keys, 0, sizeof(keys));
  GamepadReleaseAll();
  PadWindowFocused(0);
  PadSetMouseLeft(0);
}

UTEST_F_TEARDOWN(pad_mouse) {
  PadWindowFocused(0);
  PadSetMouseLeft(0);
}

UTEST_F(pad_mouse, holding_the_left_mouse_button_presses_square_for_player_one) {
  PadSetMouseLeft(1);
  ASSERT_EQ((uint32_t)PAD_SQUARE, PadMouseHeld(PAD_PLAYER_ONE));
}

UTEST_F(pad_mouse, the_left_mouse_button_let_go_presses_nothing) {
  ASSERT_EQ(0u, PadMouseHeld(PAD_PLAYER_ONE));
}

UTEST_F(pad_mouse, the_left_mouse_button_presses_nothing_for_player_two) {
  PadSetMouseLeft(1);
  ASSERT_EQ(0u, PadMouseHeld(PAD_PLAYER_TWO));
}

UTEST_F(pad_mouse, a_held_left_mouse_button_spins_on_player_ones_pad) {
  PadSetMouseLeft(1);
  ASSERT_EQ(HELD(PAD_SQUARE), SwPadRead(PAD_PLAYER_ONE));
}

UTEST_F(pad_mouse, the_click_that_focuses_the_window_doesnt_spin) {
  PadWindowFocused(1);
  PadSetMouseLeft(1);
  ASSERT_EQ(0u, SwPadRead(PAD_PLAYER_ONE));
}

UTEST_F(pad_mouse, a_focusing_click_seen_just_before_the_focus_doesnt_spin) {
  PadSetMouseLeft(1);
  PadWindowFocused(1);
  ASSERT_EQ(0u, SwPadRead(PAD_PLAYER_ONE));
}

UTEST_F(pad_mouse, a_click_after_the_focusing_click_is_let_go_spins) {
  PadWindowFocused(1);
  PadSetMouseLeft(1);
  PadSetMouseLeft(0);
  PadSetMouseLeft(1);
  ASSERT_EQ(HELD(PAD_SQUARE), SwPadRead(PAD_PLAYER_ONE));
}
