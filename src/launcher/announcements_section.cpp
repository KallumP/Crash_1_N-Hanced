/*
 * the newest announcements the player hasn't dismissed, in the launcher's News
 * tab, listed by c1x's tools in the background when it opens (c1x_tools
 * list-announcements), each with a Dismiss button, and the dismissed ones too
 * after Show dismissed is clicked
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
#define SHOW_DISMISSED "Show dismissed"
#define HIDE_DISMISSED "Hide dismissed"

static background_command announcement_list;
static announcements listed;
static dismissed_announcements dismissed;
static char dismissed_path[PATH_MAX_LEN];
static int showing_dismissed;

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

static int IsDismissed(int index) {
  return IsAnnouncementDismissed(&dismissed, listed.ids[index]);
}

static int IsShown(int index) {
  return showing_dismissed || !IsDismissed(index);
}

static void DrawDismissButton(int id) {
  ImVec2 available;
  float indent;

  igSameLine(0, -1);
  igGetContentRegionAvail(&available);
  /* beside the day in a window too narrow for it */
  indent = SDL_max(0.0f, available.x - ButtonWidth(DISMISS));
  igSetCursorPosX(igGetCursorPosX() + indent);
  igPushID_Int(id);
  if (igSmallButton(DISMISS)) { Dismiss(id); }
  igPopID();
  DrawTooltip("Don't show this again.");
}

static void DrawDay(int index) {
  char day[READABLE_DAY_MAX];

  ReadableDay(listed.days[index], day, sizeof(day));
  igAlignTextToFramePadding();
  igTextDisabled("%s", day);
}

/* a dismissed one is dimmed */
static void DrawAnnouncement(int index) {
  igBeginDisabled(IsDismissed(index));
  DrawDay(index);
  if (!IsDismissed(index)) { DrawDismissButton(listed.ids[index]); }
  igTextWrapped("%s", listed.messages[index]);
  igEndDisabled();
}

int IsNewsWaiting(void) {
  return CountUndismissedAnnouncements(&listed, &dismissed) > 0;
}

static void DrawNoNews(void) {
  if (IsBackgroundCommandRunning(&announcement_list)) {
    igTextDisabled("Looking for news...");
  } else {
    igTextDisabled("No news right now.");
  }
}

static int IsAnyShown(void) {
  int i;

  for (i = 0; i < listed.count; i++) {
    if (IsShown(i)) { return 1; }
  }
  return 0;
}

static void DrawShownAnnouncements(void) {
  int i;

  for (i = 0; i < listed.count; i++) {
    if (!IsShown(i)) { continue; }
    DrawAnnouncement(i);
    igSpacing();
  }
}

static const char *ShowDismissedButtonLabel(void) {
  if (showing_dismissed) { return HIDE_DISMISSED; }
  return SHOW_DISMISSED;
}

static void DrawShowDismissedButton(void) {
  if (CountDismissedAnnouncements(&listed, &dismissed) == 0) { return; }
  igSpacing();
  if (igSmallButton(ShowDismissedButtonLabel())) { showing_dismissed = !showing_dismissed; }
}

void DrawAnnouncementsSection(void) {
  if (IsAnyShown()) {
    DrawShownAnnouncements();
  } else {
    DrawNoNews();
  }
  DrawShowDismissedButton();
}
