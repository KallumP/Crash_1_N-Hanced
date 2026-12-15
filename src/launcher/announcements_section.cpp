/*
 * the newest announcements the player hasn't dismissed, in the launcher's News
 * tab, listed by c1x's tools in the background when it opens (c1x_tools
 * list-announcements), each a card with a Dismiss button, and the dismissed
 * ones, each with a Restore button, in a Dismissed group under them after its
 * Show is clicked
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

static void WriteDismissedFile(void) {
  char text[DISMISSED_TEXT_MAX];

  DismissedAnnouncementsText(&dismissed, text, sizeof(text));
  WriteWholeFile(dismissed_path, text);
}

static void Dismiss(int index) {
  DismissAnnouncement(&dismissed, listed.ids[index]);
  WriteDismissedFile();
}

static void Restore(int index) {
  RestoreAnnouncement(&dismissed, listed.ids[index]);
  WriteDismissedFile();
}

static int IsDismissed(int index) {
  return IsAnnouncementDismissed(&dismissed, listed.ids[index]);
}

/* for a button width wide, on the line just drawn on */
static void MoveToRightEdge(float width) {
  ImVec2 available;
  float indent;

  igSameLine(0, -1);
  igGetContentRegionAvail(&available);
  /* beside what's on the line in a window too narrow for it */
  indent = SDL_max(0.0f, available.x - width);
  igSetCursorPosX(igGetCursorPosX() + indent);
}

static int DrawRightEdgeButton(const char *label, const char *tooltip) {
  int clicked;

  MoveToRightEdge(ButtonWidth(label));
  clicked = igButton(label, (ImVec2){0, 0});
  DrawTooltip(tooltip);
  return clicked;
}

static void DrawRestoreButton(int index) {
  if (DrawRightEdgeButton("Restore", "Show this as new again.")) { Restore(index); }
}

static void DrawDismissButton(int index) {
  if (DrawRightEdgeButton("Dismiss", "Move this to the dismissed news.")) {
    Dismiss(index);
  }
}

static void DrawDismissOrRestoreButton(int index) {
  if (IsDismissed(index)) {
    DrawRestoreButton(index);
  } else {
    DrawDismissButton(index);
  }
}

static void DrawDay(int index) {
  char day[READABLE_DAY_MAX];

  ReadableDay(listed.days[index], day, sizeof(day));
  igAlignTextToFramePadding();
  igTextDisabled("%s", day);
}

static void DrawNewBadge(void) {
  DrawBadge("New", NOTICE_COLOUR, "You haven't dismissed this yet.");
  igSameLine(0, -1);
}

static void DrawAnnouncement(int index) {
  if (!BeginCard(listed.ids[index])) { return; }
  if (!IsDismissed(index)) { DrawNewBadge(); }
  DrawDay(index);
  DrawDismissOrRestoreButton(index);
  igBeginDisabled(IsDismissed(index));
  igTextWrapped("%s", listed.messages[index]);
  igEndDisabled();
  EndCard();
}

int IsNewsWaiting(void) {
  return CountUndismissedAnnouncements(&listed, &dismissed) > 0;
}

static void DrawNoNews(void) {
  if (IsBackgroundCommandRunning(&announcement_list)) {
    igTextDisabled("Looking for news...");
  } else if (listed.count > 0) {
    igTextDisabled("No new news.");
  } else {
    igTextDisabled("No news right now.");
  }
}

static void DrawAnnouncementsWhere(int is_dismissed) {
  int i;

  for (i = 0; i < listed.count; i++) {
    if (IsDismissed(i) == is_dismissed) { DrawAnnouncement(i); }
  }
}

static const char *ShowDismissedButtonLabel(void) {
  if (showing_dismissed) { return "Hide"; }
  return "Show";
}

static void DrawShowDismissedButton(void) {
  const char *label;

  label = ShowDismissedButtonLabel();
  MoveToRightEdge(ButtonWidth(label));
  if (igSmallButton(label)) { showing_dismissed = !showing_dismissed; }
}

static void DrawDismissedGroup(void) {
  if (CountDismissedAnnouncements(&listed, &dismissed) == 0) { return; }
  DrawGroupTitle("Dismissed");
  DrawShowDismissedButton();
  if (showing_dismissed) { DrawAnnouncementsWhere(1); }
}

void DrawAnnouncementsSection(void) {
  if (IsNewsWaiting()) {
    DrawAnnouncementsWhere(0);
  } else {
    DrawNoNews();
  }
  DrawDismissedGroup();
}
