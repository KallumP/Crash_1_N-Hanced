/*
 * the newest announcements the player hasn't dismissed, in the launcher's News
 * tab, listed by c1x's tools in the background when it opens (c1x_tools
 * list-announcements), each with a Dismiss button
 */
#include <SDL2/SDL.h>
#define CIMGUI_DEFINE_ENUMS_AND_STRUCTS
#include "cimgui.h"
#include "announcements_section.h"
#include "announcements.h"
#include "dismissed_announcements.h"
#include "command.h"
#include "days.h"
#include "paths.h"
#include "text_file.h"
#include "tools.h"
#include "ui.h"

#define COMMAND_MAX (PATH_MAX_LEN + 64)
#define DISMISS "Dismiss"
#define NEWS_LABEL_MAX 32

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

void StartAnnouncementsSection(const char *repo) {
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
  DismissedAnnouncementsText(&dismissed, text, sizeof(text));
  WriteWholeFile(dismissed_path, text);
}

static int IsShown(int index) {
  return !IsAnnouncementDismissed(&dismissed, listed.ids[index]);
}

static void DrawAnnouncement(int index) {
  char day[READABLE_DAY_MAX];
  ImVec2 available;
  float indent;

  ReadableDay(listed.days[index], day, sizeof(day));
  igAlignTextToFramePadding();
  igTextDisabled("%s", day);
  igSameLine(0, -1);
  igGetContentRegionAvail(&available);
  indent = SDL_max(0.0f, available.x - ButtonWidth(DISMISS)); /* beside the day in a window too narrow for it */
  igSetCursorPosX(igGetCursorPosX() + indent);
  igPushID_Int(listed.ids[index]);
  if (igSmallButton(DISMISS)) { Dismiss(listed.ids[index]); }
  igPopID();
  DrawTooltip("Don't show this again.");
  igTextWrapped("%s", listed.messages[index]);
}

/* the ### keeps the tab the same tab while its count changes */
const char *NewsTabLabel(void) {
  static char label[NEWS_LABEL_MAX];
  int count;

  count = CountUndismissedAnnouncements(&listed, &dismissed);
  if (count == 0) { return "News###news"; }
  SDL_snprintf(label, sizeof(label), "News (%d)###news", count);
  return label;
}

static void DrawNoNews(void) {
  if (IsBackgroundCommandRunning(&announcement_list)) {
    igTextDisabled("Looking for news...");
  } else {
    igTextDisabled("No news right now.");
  }
}

void DrawAnnouncementsSection(void) {
  int i;

  if (CountUndismissedAnnouncements(&listed, &dismissed) == 0) {
    DrawNoNews();
    return;
  }
  for (i = 0; i < listed.count; i++) {
    if (!IsShown(i)) { continue; }
    DrawAnnouncement(i);
    igSpacing();
  }
}
