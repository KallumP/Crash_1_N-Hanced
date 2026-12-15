#include <string.h>
#include <SDL2/SDL.h>
#include "utest.h"
#include "launcher/dismissed_announcements.h"

UTEST(launcher_dismissed_announcements, reads_an_id_a_line) {
  dismissed_announcements dismissed;

  ReadDismissedAnnouncements("3\n7\n", &dismissed);
  ASSERT_EQ(2, dismissed.count);
  ASSERT_EQ(3, dismissed.ids[0]);
  ASSERT_EQ(7, dismissed.ids[1]);
}

UTEST(launcher_dismissed_announcements, reads_an_id_on_a_crlf_line) {
  dismissed_announcements dismissed;

  ReadDismissedAnnouncements("3\r\n", &dismissed);
  ASSERT_TRUE(IsAnnouncementDismissed(&dismissed, 3));
}

UTEST(launcher_dismissed_announcements, reads_a_last_id_with_no_line_end) {
  dismissed_announcements dismissed;

  ReadDismissedAnnouncements("3\n12", &dismissed);
  ASSERT_TRUE(IsAnnouncementDismissed(&dismissed, 12));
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

/* the file's text with the ids 1 to one more than it keeps */
static const char *OneMoreThanItKeeps(void) {
  static char text[(DISMISSED_MAX + 1) * 4];
  int id;

  text[0] = 0;
  for (id = 1; id <= DISMISSED_MAX + 1; id++) {
    SDL_snprintf(text + strlen(text), sizeof(text) - strlen(text), "%d\n", id);
  }
  return text;
}

UTEST(launcher_dismissed_announcements, reads_no_more_than_it_keeps) {
  dismissed_announcements dismissed;

  ReadDismissedAnnouncements(OneMoreThanItKeeps(), &dismissed);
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

/* dismissed, full with the ids 1 to DISMISSED_MAX */
static void FillDismissed(dismissed_announcements *dismissed) {
  int id;

  dismissed->count = 0;
  for (id = 1; id <= DISMISSED_MAX; id++) { DismissAnnouncement(dismissed, id); }
}

UTEST(launcher_dismissed_announcements, dismissing_one_when_full_drops_the_oldest) {
  dismissed_announcements dismissed;

  FillDismissed(&dismissed);
  DismissAnnouncement(&dismissed, DISMISSED_MAX + 1);
  ASSERT_FALSE(IsAnnouncementDismissed(&dismissed, 1));
}

UTEST(launcher_dismissed_announcements, dismissing_one_when_full_keeps_it) {
  dismissed_announcements dismissed;

  FillDismissed(&dismissed);
  DismissAnnouncement(&dismissed, DISMISSED_MAX + 1);
  ASSERT_TRUE(IsAnnouncementDismissed(&dismissed, DISMISSED_MAX + 1));
}

UTEST(launcher_dismissed_announcements, reading_more_than_it_keeps_drops_the_oldest) {
  dismissed_announcements dismissed;

  ReadDismissedAnnouncements(OneMoreThanItKeeps(), &dismissed);
  ASSERT_FALSE(IsAnnouncementDismissed(&dismissed, 1));
}

UTEST(launcher_dismissed_announcements, its_file_holds_each_dismissed_id_a_line_oldest_first) {
  dismissed_announcements dismissed;
  char text[DISMISSED_TEXT_MAX];

  dismissed.count = 0;
  DismissAnnouncement(&dismissed, 7);
  DismissAnnouncement(&dismissed, 3);
  DismissedAnnouncementsText(&dismissed, text, sizeof(text));
  ASSERT_STREQ("7\n3\n", text);
}

UTEST(launcher_dismissed_announcements, its_file_is_empty_with_none_dismissed) {
  dismissed_announcements dismissed;
  char text[DISMISSED_TEXT_MAX];

  dismissed.count = 0;
  DismissedAnnouncementsText(&dismissed, text, sizeof(text));
  ASSERT_STREQ("", text);
}

/* the biggest id ReadId reads, ID_DIGITS_MAX nines */
#define BIGGEST_ID 999999999

UTEST(launcher_dismissed_announcements, its_file_holds_the_last_id_whole_when_every_id_is_longest) {
  dismissed_announcements dismissed;
  static char text[DISMISSED_TEXT_MAX];
  int i;

  dismissed.count = 0;
  for (i = DISMISSED_MAX - 1; i >= 0; i--) { DismissAnnouncement(&dismissed, BIGGEST_ID - i); }
  DismissedAnnouncementsText(&dismissed, text, sizeof(text));
  ASSERT_GE(strlen(text), sizeof("\n999999999\n") - 1);
  ASSERT_STREQ("\n999999999\n", text + strlen(text) - (sizeof("\n999999999\n") - 1));
}

/* listed, with the ids 1 to count */
static void ListIds(announcements *listed, int count) {
  int id;

  listed->count = count;
  for (id = 1; id <= count; id++) { listed->ids[id - 1] = id; }
}

UTEST(launcher_dismissed_announcements, counts_every_listed_one_with_none_dismissed) {
  announcements listed;
  dismissed_announcements dismissed;

  ListIds(&listed, 3);
  dismissed.count = 0;
  ASSERT_EQ(3, CountUndismissedAnnouncements(&listed, &dismissed));
}

UTEST(launcher_dismissed_announcements, counts_the_listed_ones_not_dismissed) {
  announcements listed;
  dismissed_announcements dismissed;

  ListIds(&listed, 3);
  ReadDismissedAnnouncements("2\n", &dismissed);
  ASSERT_EQ(2, CountUndismissedAnnouncements(&listed, &dismissed));
}

UTEST(launcher_dismissed_announcements, counts_none_with_every_listed_one_dismissed) {
  announcements listed;
  dismissed_announcements dismissed;

  ListIds(&listed, 2);
  ReadDismissedAnnouncements("1\n2\n", &dismissed);
  ASSERT_EQ(0, CountUndismissedAnnouncements(&listed, &dismissed));
}

UTEST(launcher_dismissed_announcements, counts_none_with_none_listed) {
  announcements listed;
  dismissed_announcements dismissed;

  listed.count = 0;
  ReadDismissedAnnouncements("1\n", &dismissed);
  ASSERT_EQ(0, CountUndismissedAnnouncements(&listed, &dismissed));
}

UTEST(launcher_dismissed_announcements, counts_every_one_of_a_full_list) {
  announcements listed;
  dismissed_announcements dismissed;

  ListIds(&listed, ANNOUNCEMENTS_MAX);
  dismissed.count = 0;
  ASSERT_EQ(ANNOUNCEMENTS_MAX, CountUndismissedAnnouncements(&listed, &dismissed));
}

UTEST(launcher_dismissed_announcements, doesnt_count_a_dismissed_id_not_listed) {
  announcements listed;
  dismissed_announcements dismissed;

  ListIds(&listed, 2);
  ReadDismissedAnnouncements("9\n", &dismissed);
  ASSERT_EQ(2, CountUndismissedAnnouncements(&listed, &dismissed));
}

UTEST(launcher_dismissed_announcements, counts_the_listed_ones_dismissed) {
  announcements listed;
  dismissed_announcements dismissed;

  ListIds(&listed, 3);
  ReadDismissedAnnouncements("1\n3\n", &dismissed);
  ASSERT_EQ(2, CountDismissedAnnouncements(&listed, &dismissed));
}

UTEST(launcher_dismissed_announcements, counts_no_dismissed_one_thats_not_listed) {
  announcements listed;
  dismissed_announcements dismissed;

  ListIds(&listed, 2);
  ReadDismissedAnnouncements("9\n", &dismissed);
  ASSERT_EQ(0, CountDismissedAnnouncements(&listed, &dismissed));
}

UTEST(launcher_dismissed_announcements, a_restored_one_is_no_longer_dismissed) {
  dismissed_announcements dismissed;

  ReadDismissedAnnouncements("3\n7\n", &dismissed);
  RestoreAnnouncement(&dismissed, 3);
  ASSERT_FALSE(IsAnnouncementDismissed(&dismissed, 3));
}

UTEST(launcher_dismissed_announcements, restoring_one_keeps_the_others_in_order) {
  dismissed_announcements dismissed;

  ReadDismissedAnnouncements("3\n7\n9\n", &dismissed);
  RestoreAnnouncement(&dismissed, 7);
  ASSERT_EQ(2, dismissed.count);
  ASSERT_EQ(3, dismissed.ids[0]);
  ASSERT_EQ(9, dismissed.ids[1]);
}

UTEST(launcher_dismissed_announcements, restoring_one_not_dismissed_changes_nothing) {
  dismissed_announcements dismissed;

  ReadDismissedAnnouncements("3\n7\n", &dismissed);
  RestoreAnnouncement(&dismissed, 5);
  ASSERT_EQ(2, dismissed.count);
}
