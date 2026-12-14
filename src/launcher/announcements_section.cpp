/*
 * the announcements above the launcher's tabs, each with a Dismiss button that
 * keeps it from showing again (announcements.h)
 */
#include <SDL2/SDL.h>
#define CIMGUI_DEFINE_ENUMS_AND_STRUCTS
#include "cimgui.h"
#include "announcements_section.h"
#include "announcements.h"
#include "dismissed_announcements.h"
#include "command.h"
#include "online_levels.h"
#include "paths.h"
#include "text_file.h"
#include "tools.h"
#include "ui.h"

#define COMMAND_MAX (PATH_MAX_LEN + 64)
#define DISMISS "Dismiss"

static background_command announcement_list;
static announcements listed;
static dismissed_announcements dismissed;
static char dismissed_path[PATH_MAX_LEN];

static void ReadDismissedFile(void) {
  char *text;

  text = ReadWholeFileOrEmpty(dismissed_path);
  ReadDismissedAnnouncements(text, &dismissed);
  SDL_free(text);
}

void StartAnnouncements(const char *repo) {
  char command[COMMAND_MAX];

  JoinPath(dismissed_path, sizeof(dismissed_path), repo, DISMISSED_ANNOUNCEMENTS_FILE);
  ReadDismissedFile();
  if (!AreToolsBuilt(repo)) { return; }
  if (!ListAnnouncementsCommand(repo, command, sizeof(command))) { return; }
  StartBackgroundCommand(&announcement_list, repo, command);
}

void UpdateAnnouncementsSection(void) {
  int was_listing, finished;

  was_listing = IsBackgroundCommandRunning(&announcement_list);
  finished = UpdateBackgroundCommand(&announcement_list);
  if (was_listing || finished) {
    FindAnnouncements(announcement_list.output, &listed);
  }
}

void StopAnnouncementsSection(void) {
  StopBackgroundCommand(&announcement_list);
}

static void Dismiss(int id) {
  char text[DISMISSED_TEXT_MAX];

  DismissAnnouncement(&dismissed, id);
  DismissedAnnouncementsText(&dismissed, &listed, text, sizeof(text));
  WriteWholeFile(dismissed_path, text);
}

static int ShownCount(void) {
  int i, count;

  count = 0;
  for (i = 0; i < listed.count; i++) {
    if (!IsAnnouncementDismissed(&dismissed, listed.ids[i])) { count++; }
  }
  return count;
}

/* its day, a Dismiss button on the right of that line, then its message */
static void DrawAnnouncement(int index) {
  char day[ONLINE_READABLE_DAY_MAX];
  ImVec2 available;

  ReadableDay(listed.days[index], day, sizeof(day));
  igAlignTextToFramePadding();
  igTextDisabled("%s", day);
  igSameLine(0, -1);
  igGetContentRegionAvail(&available);
  igSetCursorPosX(igGetCursorPosX() + SDL_max(0.0f, available.x - ButtonWidth(DISMISS)));
  igPushID_Int(listed.ids[index]);
  if (igSmallButton(DISMISS)) { Dismiss(listed.ids[index]); }
  igPopID();
  DrawTooltip("Don't show this again.");
  igTextWrapped("%s", listed.messages[index]);
}

void DrawAnnouncementsSection(void) {
  int i;

  if (ShownCount() == 0) { return; }
  DrawHeading("News");
  for (i = 0; i < listed.count; i++) {
    if (IsAnnouncementDismissed(&dismissed, listed.ids[i])) { continue; }
    DrawAnnouncement(i);
    igSpacing();
  }
  igSpacing();
}
