#include <string.h>
#include "utest.h"
#include "launcher/tool_output.h"

UTEST(launcher_tool_output, an_id_is_the_number_text_starts_with) {
  size_t digits;

  ASSERT_EQ(17302, ReadId("17302\tkallum", &digits));
  ASSERT_EQ((size_t)5, digits);
}

UTEST(launcher_tool_output, text_that_doesnt_start_with_a_number_has_no_id) {
  size_t digits;

  ASSERT_EQ(0, ReadId("tide", &digits));
}

UTEST(launcher_tool_output, an_id_of_nine_digits_is_read) {
  size_t digits;

  ASSERT_EQ(999999999, ReadId("999999999", &digits));
}

UTEST(launcher_tool_output, an_id_of_ten_digits_is_too_long_for_an_int) {
  size_t digits;

  ASSERT_EQ(0, ReadId("1000000000", &digits));
}

UTEST(launcher_tool_output, a_complete_line_is_what_follows_its_prefix) {
  const char *line;
  size_t length;

  line = CompleteLineAfter("noise\nlevel: tide\nmore\n", "level: ", &length);
  ASSERT_EQ((size_t)4, length);
  ASSERT_EQ(0, strncmp("tide", line, length));
}

UTEST(launcher_tool_output, a_line_ending_in_crlf_stops_before_it) {
  size_t length;

  ASSERT_TRUE(CompleteLineAfter("level: tide\r\n", "level: ", &length) != 0);
  ASSERT_EQ((size_t)4, length);
}

UTEST(launcher_tool_output, a_line_that_hasnt_ended_isnt_complete) {
  size_t length;

  ASSERT_TRUE(CompleteLineAfter("level: ti", "level: ", &length) == 0);
}

UTEST(launcher_tool_output, output_without_the_prefix_has_no_line) {
  size_t length;

  ASSERT_TRUE(CompleteLineAfter("noise\n", "level: ", &length) == 0);
}
