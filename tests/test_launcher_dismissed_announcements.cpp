#include <string.h>
#include "utest.h"
#include "launcher/dismissed_announcements.h"

UTEST(launcher_dismissed_announcements, reads_an_id_a_line) {
  dismissed_announcements dismissed;

  ReadDismissedAnnouncements("3\r\n7\n12", &dismissed);
  ASSERT_EQ(3, dismissed.count);
  ASSERT_EQ(3, dismissed.ids[0]);
  ASSERT_EQ(7, dismissed.ids[1]);
  ASSERT_EQ(12, dismissed.ids[2]);
}

UTEST(launcher_dismissed_announcements, reads_none_from_an_empty_file) {
  dismissed_announcements dismissed;

  ReadDismissedAnnouncements("", &dismissed);
  ASSERT_EQ(0, dismissed.count);
}

UTEST(launcher_dismissed_announcements, skips_a_line_that_isnt_an_id) {
  dismissed_announcements dismissed;

  ReadDismissedAnnouncements("x\n4y\n\n9\n", &dismissed);
  ASSERT_EQ(1, dismissed.count);
  ASSERT_EQ(9, dismissed.ids[0]);
}

UTEST(launcher_dismissed_announcements, skips_an_id_too_big_for_an_int) {
  dismissed_announcements dismissed;

  ReadDismissedAnnouncements("99999999999\n", &dismissed);
  ASSERT_EQ(0, dismissed.count);
}

UTEST(launcher_dismissed_announcements, reads_no_more_than_it_keeps) {
  dismissed_announcements dismissed;
  static char text[(DISMISSED_MAX + 1) * 3];
  int i;

  text[0] = 0;
  for (i = 0; i <= DISMISSED_MAX; i++) { strcat(text, "5\n"); }
  ReadDismissedAnnouncements(text, &dismissed);
  ASSERT_EQ(DISMISSED_MAX, dismissed.count);
}

UTEST(launcher_dismissed_announcements, an_id_read_is_dismissed) {
  dismissed_announcements dismissed;

  ReadDismissedAnnouncements("3\n", &dismissed);
  ASSERT_TRUE(IsAnnouncementDismissed(&dismissed, 3));
}

UTEST(launcher_dismissed_announcements, an_id_not_read_isnt_dismissed) {
  dismissed_announcements dismissed;

  ReadDismissedAnnouncements("3\n", &dismissed);
  ASSERT_FALSE(IsAnnouncementDismissed(&dismissed, 4));
}

UTEST(launcher_dismissed_announcements, dismissing_one_makes_it_dismissed) {
  dismissed_announcements dismissed;

  dismissed.count = 0;
  DismissAnnouncement(&dismissed, 5);
  ASSERT_TRUE(IsAnnouncementDismissed(&dismissed, 5));
}

UTEST(launcher_dismissed_announcements, dismissing_one_twice_keeps_it_once) {
  dismissed_announcements dismissed;

  dismissed.count = 0;
  DismissAnnouncement(&dismissed, 5);
  DismissAnnouncement(&dismissed, 5);
  ASSERT_EQ(1, dismissed.count);
}

UTEST(launcher_dismissed_announcements, dismissing_one_when_full_keeps_what_it_has) {
  dismissed_announcements dismissed;
  int i;

  dismissed.count = 0;
  for (i = 1; i <= DISMISSED_MAX; i++) { DismissAnnouncement(&dismissed, i); }
  DismissAnnouncement(&dismissed, DISMISSED_MAX + 1);
  ASSERT_EQ(DISMISSED_MAX, dismissed.count);
  ASSERT_FALSE(IsAnnouncementDismissed(&dismissed, DISMISSED_MAX + 1));
}

UTEST(launcher_dismissed_announcements, its_file_keeps_the_listed_ones_dismissed) {
  dismissed_announcements dismissed;
  static announcements listed;
  char text[DISMISSED_TEXT_MAX];

  FindAnnouncements("announcement: 3\t2026-12-14\tnew\nannouncement: 2\t2026-12-01\told\n",
    &listed);
  ReadDismissedAnnouncements("1\n2\n3\n", &dismissed);
  DismissedAnnouncementsText(&dismissed, &listed, text, sizeof(text));
  ASSERT_STREQ("3\n2\n", text);
}

UTEST(launcher_dismissed_announcements, its_file_is_empty_with_none_listed_dismissed) {
  dismissed_announcements dismissed;
  static announcements listed;
  char text[DISMISSED_TEXT_MAX];

  FindAnnouncements("announcement: 3\t2026-12-14\tnew\n", &listed);
  ReadDismissedAnnouncements("1\n", &dismissed);
  DismissedAnnouncementsText(&dismissed, &listed, text, sizeof(text));
  ASSERT_STREQ("", text);
}

UTEST(launcher_dismissed_announcements, its_file_fits_every_listed_id_at_its_longest) {
  dismissed_announcements dismissed;
  static announcements listed;
  char text[DISMISSED_TEXT_MAX];
  int i;

  listed.count = ANNOUNCEMENTS_MAX;
  dismissed.count = 0;
  for (i = 0; i < ANNOUNCEMENTS_MAX; i++) {
    listed.ids[i] = 999999990 + i;
    DismissAnnouncement(&dismissed, listed.ids[i]);
  }
  DismissedAnnouncementsText(&dismissed, &listed, text, sizeof(text));
  ASSERT_EQ((size_t)DISMISSED_TEXT_MAX - 1, strlen(text));
}
