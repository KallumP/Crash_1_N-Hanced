#include "utest.h"
#include "test_files.h"

UTEST(text_has_line, a_line_ending_in_a_line_feed_is_found) {
  ASSERT_TRUE(TextHasLine("OUT = game\nCC = gcc\n", "OUT = game"));
}

UTEST(text_has_line, a_line_ending_as_a_windows_checkout_does_is_found) {
  ASSERT_TRUE(TextHasLine("OUT = game\r\nCC = gcc\r\n", "OUT = game"));
}

UTEST(text_has_line, the_start_of_a_longer_line_isnt_found) {
  ASSERT_FALSE(TextHasLine("OUT = game.exe\n", "OUT = game"));
}

UTEST(text_has_line, the_end_of_a_longer_line_isnt_found) {
  ASSERT_FALSE(TextHasLine("LAUNCHER_OUT = game\n", "OUT = game"));
}

UTEST(text_has_line, no_line_is_found_in_empty_text) {
  ASSERT_FALSE(TextHasLine("", "OUT = game"));
}

UTEST(text_has_line, a_line_is_found_after_a_longer_line_ending_the_same) {
  ASSERT_TRUE(TextHasLine("LAUNCHER_OUT = game\nOUT = game\n", "OUT = game"));
}

UTEST(text_has_line, the_last_line_is_found_without_a_line_end) {
  ASSERT_TRUE(TextHasLine("CC = gcc\nOUT = game", "OUT = game"));
}
