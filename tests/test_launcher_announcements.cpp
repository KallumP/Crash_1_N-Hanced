#include <string.h>
#include "utest.h"
#include "launcher/announcements.h"
#include "test_tools_command.h"

UTEST(launcher_announcements, the_list_runs_from_the_tools) {
  char command[512];

  ASSERT_TRUE(ListAnnouncementsCommand(REPO, command, sizeof(command)));
  ASSERT_STREQ(TOOLS " list-announcements", command);
}

UTEST(launcher_announcements, reads_an_announcements_id_day_and_message) {
  static announcements found;

  FindAnnouncements("announcement: 3\t2026-12-14\tv1.5 is out\n", &found);
  ASSERT_EQ(1, found.count);
  ASSERT_EQ(3, found.ids[0]);
  ASSERT_STREQ("2026-12-14", found.days[0]);
  ASSERT_STREQ("v1.5 is out", found.messages[0]);
}

UTEST(launcher_announcements, reads_each_line_in_order) {
  static announcements found;

  FindAnnouncements("announcement: 3\t2026-12-14\tnew\nannouncement: 2\t2026-12-01\told\n", &found);
  ASSERT_EQ(2, found.count);
  ASSERT_EQ(2, found.ids[1]);
}

UTEST(launcher_announcements, a_message_ending_in_crlf_is_read_without_it) {
  static announcements found;

  FindAnnouncements("announcement: 3\t2026-12-14\tnew\r\n", &found);
  ASSERT_STREQ("new", found.messages[0]);
}

UTEST(launcher_announcements, none_are_read_from_output_saying_there_are_none) {
  static announcements found;

  FindAnnouncements("no announcements\n", &found);
  ASSERT_EQ(0, found.count);
}

UTEST(launcher_announcements, a_line_not_all_there_yet_is_left_out) {
  static announcements found;

  FindAnnouncements("announcement: 3\t2026-12-14\tv1.5 is", &found);
  ASSERT_EQ(0, found.count);
}

UTEST(launcher_announcements, a_line_without_an_id_is_left_out) {
  static announcements found;

  FindAnnouncements("announcement: x\t2026-12-14\tv1.5 is out\n", &found);
  ASSERT_EQ(0, found.count);
}

UTEST(launcher_announcements, a_line_without_a_message_is_left_out) {
  static announcements found;

  FindAnnouncements("announcement: 3\t2026-12-14\n", &found);
  ASSERT_EQ(0, found.count);
}

UTEST(launcher_announcements, a_line_with_no_tab_after_its_id_is_left_out) {
  static announcements found;

  FindAnnouncements("announcement: 3x\t2026-12-14\tv1.5 is out\n", &found);
  ASSERT_EQ(0, found.count);
}

UTEST(launcher_announcements, a_line_with_a_day_one_past_its_limit_is_left_out) {
  static announcements found;

  FindAnnouncements("announcement: 3\t2026-12-14x\tv1.5 is out\n", &found);
  ASSERT_EQ(0, found.count);
}

/* an announcement's line with a message of length a's */
static const char *LineWithMessageOf(size_t length) {
  static char output[ANNOUNCEMENT_TEXT_MAX + 64];
  size_t start;

  strcpy(output, "announcement: 3\t2026-12-14\t");
  start = strlen(output);
  memset(output + start, 'a', length);
  strcpy(output + start + length, "\n");
  return output;
}

UTEST(launcher_announcements, a_message_as_long_as_it_keeps_is_read_whole) {
  static announcements found;

  FindAnnouncements(LineWithMessageOf(ANNOUNCEMENT_TEXT_MAX - 1), &found);
  ASSERT_EQ(static_cast<size_t>(ANNOUNCEMENT_TEXT_MAX - 1), strlen(found.messages[0]));
}

UTEST(launcher_announcements, a_message_too_long_is_cut_short) {
  static announcements found;

  FindAnnouncements(LineWithMessageOf(ANNOUNCEMENT_TEXT_MAX), &found);
  ASSERT_EQ(static_cast<size_t>(ANNOUNCEMENT_TEXT_MAX - 1), strlen(found.messages[0]));
}

UTEST(launcher_announcements, reads_no_more_than_it_keeps) {
  static announcements found;
  static char output[(ANNOUNCEMENTS_MAX + 1) * 48];
  int i;

  output[0] = 0;
  for (i = 0; i <= ANNOUNCEMENTS_MAX; i++) {
    strcat(output, "announcement: 3\t2026-12-14\thi\n");
  }
  FindAnnouncements(output, &found);
  ASSERT_EQ(ANNOUNCEMENTS_MAX, found.count);
}
