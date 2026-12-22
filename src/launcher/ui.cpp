/*
 * the launcher's look (fonts and style), and parts of its window that
 * several sections draw
 */
#include <SDL2/SDL.h>
#define CIMGUI_DEFINE_ENUMS_AND_STRUCTS
#include "cimgui.h"
#include "ui.h"
#include "paths.h"

#define BODY_FONT_SIZE    18.0f
#define HEADING_FONT_SIZE 22.0f
#define TOOLTIP_WRAP_WIDTH 420.0f /* tooltip lines wrap at this width */
#define FIELD_GROUP_GAP 6.0f /* space above a group's title */
#define OUTPUT_HEIGHT 160
#define BIG_BUTTON_SIZE ((ImVec2){240, 48})
#define LEVEL_LIST_CELL_PADDING ((ImVec2){10, 5})
#define LEVEL_LIST_GROUP_COLOUR ((ImVec4){0.16f, 0.29f, 0.48f, 1.0f})
#define DOT_SIZE 0.3f /* a dot's radius, as a share of a line of text's height */
#define LEVEL_LIST_GROUP_GAP 10.0f /* space above every group's title but the first */
#define DANGER_COLOUR         ((ImVec4){0.6f, 0.22f, 0.2f, 1.0f})
#define DANGER_HOVERED_COLOUR ((ImVec4){0.75f, 0.28f, 0.25f, 1.0f})
#define DANGER_ACTIVE_COLOUR  ((ImVec4){0.85f, 0.32f, 0.28f, 1.0f})
#define CARD_PADDING ((ImVec2){14, 10})
#define CARD_COLOUR  ((ImVec4){0.13f, 0.15f, 0.19f, 1.0f})
#define NOTICE_TAB_COLOUR         ((ImVec4){0.62f, 0.40f, 0.10f, 1.0f})
#define NOTICE_TAB_HOVERED_COLOUR ((ImVec4){0.70f, 0.46f, 0.13f, 1.0f})
#define NOTICE_TAB_OPEN_COLOUR    ((ImVec4){0.76f, 0.50f, 0.14f, 1.0f})

static ImFont *heading_font; /* 0 to use the body font */
static ImFont *bold_font;    /* the heading's at the body's size, or 0 */

/* a sans font family on Windows, Debian and Ubuntu, Fedora, Fedora's variable Noto,
   Arch's Noto, then Fedora's and Arch's DejaVu: a heading is in the same family as
   the body, in its bold where there is one */
static const char *BODY_FONTS[] = {
  "C:/Windows/Fonts/segoeui.ttf",
  "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
  "/usr/share/fonts/google-noto/NotoSans-Regular.ttf",
  "/usr/share/fonts/google-noto-vf/NotoSans[wght].ttf",
  "/usr/share/fonts/noto/NotoSans-Regular.ttf",
  "/usr/share/fonts/dejavu-sans-fonts/DejaVuSans.ttf",
  "/usr/share/fonts/TTF/DejaVuSans.ttf",
};
static const char *HEADING_FONTS[] = {
  "C:/Windows/Fonts/segoeuib.ttf",
  "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf",
  "/usr/share/fonts/google-noto/NotoSans-Bold.ttf",
  "/usr/share/fonts/google-noto-vf/NotoSans[wght].ttf",
  "/usr/share/fonts/noto/NotoSans-Bold.ttf",
  "/usr/share/fonts/dejavu-sans-fonts/DejaVuSans-Bold.ttf",
  "/usr/share/fonts/TTF/DejaVuSans-Bold.ttf",
};

/* imgui's default Latin-1, and General Punctuation for the curly quotes, dashes
   and ellipsis news is written with; imgui keeps the pointer, so it's static */
static const ImWchar FONT_CHARACTERS[] = { 0x0020, 0x00FF, 0x2000, 0x206F, 0 };

static ImFont *AddFont(const char *path, float size) {
  return ImFontAtlas_AddFontFromFileTTF(igGetIO()->Fonts, path, size, 0, FONT_CHARACTERS);
}

static const char *HeadingFontFor(int family) {
  const char *choices[2];

  choices[0] = HEADING_FONTS[family];
  choices[1] = BODY_FONTS[family];
  return choices[FirstFileThere(choices, 2) == 0 ? 0 : 1];
}

/* the system's font, or imgui's own if it's missing; call before the first frame */
void LoadLauncherFonts(void) {
  int family;
  const char *heading;

  family = FirstFileThere(BODY_FONTS, SDL_arraysize(BODY_FONTS));
  if (family < 0 || !AddFont(BODY_FONTS[family], BODY_FONT_SIZE)) { return; }
  heading = HeadingFontFor(family);
  heading_font = AddFont(heading, HEADING_FONT_SIZE);
  bold_font = AddFont(heading, BODY_FONT_SIZE);
}

void SetLauncherStyle(void) {
  ImGuiStyle *style;

  style = igGetStyle();
  igStyleColorsDark(style);
  style->WindowPadding = (ImVec2){18, 16};
  style->WindowBorderSize = 0; /* it fills the sdl window */
  style->FramePadding = (ImVec2){10, 5};
  style->ItemSpacing = (ImVec2){10, 8};
  style->ItemInnerSpacing = (ImVec2){8, 6};
  style->FrameRounding = 4;
  style->GrabRounding = 4;
  style->TabRounding = 4;
  style->ChildRounding = 4;
  style->PopupRounding = 4;
}

/* a section's title, with a line under it */
void DrawHeading(const char *text) {
  if (heading_font) { igPushFont(heading_font); }
  igText("%s", text);
  if (heading_font) { igPopFont(); }
  igSeparator();
}

/* a button for the main thing to do, in the heading font */
int DrawBigButton(const char *label) {
  int pressed;

  if (heading_font) { igPushFont(heading_font); }
  pressed = igButton(label, BIG_BUTTON_SIZE);
  if (heading_font) { igPopFont(); }
  return pressed;
}

float TextWidth(const char *text) {
  ImVec2 size;

  igCalcTextSize(&size, text, 0, false, -1);
  return size.x;
}

/* how wide a button showing text is */
float ButtonWidth(const char *text) {
  ImVec2 text_size;

  igCalcTextSize(&text_size, text, 0, false, -1);
  return text_size.x + 2 * igGetStyle()->FramePadding.x;
}

/* how far right of the cursor something width wide starts, to end at the content's
   edge; 0 in a window too narrow for it */
float RightAlignedIndent(float width) {
  ImVec2 available;

  igGetContentRegionAvail(&available);
  return SDL_max(0.0f, available.x - width);
}

/* a tooltip for the last item, greyed out or not, wrapped so a long one stays in the window */
void DrawTooltip(const char *text) {
  if (!igIsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) { return; }
  /* a greyed-out button fades all drawn with it: keep its tooltip readable */
  igPushStyleVar_Float(ImGuiStyleVar_Alpha, 1.0f);
  igBeginTooltip();
  igPushTextWrapPos(TOOLTIP_WRAP_WIDTH);
  igTextUnformatted(text, 0);
  igPopTextWrapPos();
  igEndTooltip();
  igPopStyleVar(1);
}

/* a rounded button, in the active colour while it's lit, such as the one picked of a set */
int DrawLitButton(const char *label, int lit, float width) {
  ImGuiStyle *style;
  int clicked;

  style = igGetStyle();
  igPushStyleColor_Vec4(ImGuiCol_Button, style->Colors[lit ? ImGuiCol_ButtonActive : ImGuiCol_FrameBg]);
  clicked = igButton(label, (ImVec2){ width, 0 });
  igPopStyleColor(1);
  return clicked;
}

static int toggles_drawn; /* in the toggles drawn since BeginToggles */

/* toggles drawn next go side by side, wrapping onto a new line when there's no room */
void BeginToggles(void) {
  toggles_drawn = 0;
}

/* a button named for an on/off setting, as wide as its name, lit while it's
   on; returns whether it was clicked */
int DrawToggle(const char *label, int on, const char *tooltip) {
  ImVec2 room;
  float width;
  int clicked;

  width = ButtonWidth(label);
  if (toggles_drawn++) {
    igSameLine(0, -1);
    igGetContentRegionAvail(&room);
    if (room.x < width) { igNewLine(); }
  }
  clicked = DrawLitButton(label, on, width);
  DrawTooltip(tooltip);
  return clicked;
}

/* a dimmed title over a group of settings, outside rows of fields, with a gap above it */
void DrawGroupTitle(const char *title) {
  igDummy((ImVec2){0, FIELD_GROUP_GAP});
  igTextDisabled("%s", title);
}

/* a label (hover it for tooltip) outside rows of fields; the field drawn next goes just after it */
void BeginLabelled(const char *label, const char *tooltip) {
  igAlignTextToFramePadding();
  igText("%s", label);
  DrawTooltip(tooltip);
  igSameLine(0, -1);
}

/* a box of c's output, if it has any, kept scrolled to the end while it runs */
void DrawCommandOutput(const char *id, const background_command *c) {
  if (!c->output[0]) { return; }
  igBeginChild_Str(id, (ImVec2){0, OUTPUT_HEIGHT}, true, 0);
  igPushTextWrapPos(0.0f); /* 0: wrap long lines at the box's edge */
  igTextUnformatted(c->output, 0);
  igPopTextWrapPos();
  if (IsBackgroundCommandRunning(c)) { igSetScrollHereY(1.0f); }
  igEndChild();
}

/* imgui drops a typed character when this returns nonzero */
static int FilterTypedCharacter(ImGuiInputTextCallbackData *data) {
  const typed_field *field = static_cast<const typed_field *>(data->UserData);

  return !field->is_character(data->EventChar);
}

int DrawTypedField(const typed_field *field, char *text, size_t size) {
  ImGuiInputTextFlags flags;
  int entered, clicked;

  flags = ImGuiInputTextFlags_CallbackCharFilter | ImGuiInputTextFlags_EnterReturnsTrue;
  igSetNextItemWidth(field->width);
  entered = igInputTextWithHint(field->id, field->hint, text, size, flags,
    FilterTypedCharacter, const_cast<typed_field *>(field)); /* the filter only reads it */
  if (field->box_tooltip) { DrawTooltip(field->box_tooltip); }
  igSameLine(0, -1);
  igBeginDisabled(field->needs_text && !text[0]);
  clicked = igButton(field->button, (ImVec2){0, 0}) || entered;
  DrawTooltip(field->button_tooltip);
  igEndDisabled();
  return clicked && (!field->needs_text || text[0]);
}

static int BeginLevelList(const char *id, int columns) {
  ImGuiTableFlags flags;

  flags = ImGuiTableFlags_SizingFixedFit | ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH
    | ImGuiTableFlags_PadOuterX;
  igPushStyleVar_Vec2(ImGuiStyleVar_CellPadding, LEVEL_LIST_CELL_PADDING);
  if (igBeginTable(id, columns, flags, (ImVec2){0, 0}, 0)) { return 1; }
  igPopStyleVar(1);
  return 0;
}

/* an empty, unstriped row, to space one group from the one above */
static void DrawLevelListGap(void) {
  igTableNextRow(0, LEVEL_LIST_GROUP_GAP);
  igTableSetBgColor(ImGuiTableBgTarget_RowBg0, igGetColorU32_Col(ImGuiCol_WindowBg, 1.0f), -1);
}

/* the screen x the list's rows end at: the content's edge, short of any scrollbar */
static float RowRightEdge(void) {
  ImVec2 window, content_max;

  igGetWindowPos(&window);
  igGetWindowContentRegionMax(&content_max);
  return window.x + content_max.x;
}

/* text drawn next may run on past its cell, to the row's end, instead of
   being cut off at the cell's */
static void PushRowWideClip(void) {
  ImVec2 at;

  igGetCursorScreenPos(&at);
  igPushClipRect(at, (ImVec2){RowRightEdge(), at.y + igGetFrameHeight()}, false);
}

/* a bold title on a coloured row, over the level rows under it */
void DrawLevelListGroup(const char *title) {
  if (igTableGetRowIndex() >= 0) { DrawLevelListGap(); }
  igTableNextRow(0, 0);
  igTableSetBgColor(ImGuiTableBgTarget_RowBg0, igGetColorU32_Vec4(LEVEL_LIST_GROUP_COLOUR), -1);
  igTableNextColumn();
  igAlignTextToFramePadding();
  PushRowWideClip();
  if (bold_font) { igPushFont(bold_font); }
  igText("%s", title);
  if (bold_font) { igPopFont(); }
  igPopClipRect();
}

/* a red button, for something that can't be undone; whether it was clicked */
int DrawDangerButton(const char *label, float width) {
  int clicked;

  igPushStyleColor_Vec4(ImGuiCol_Button, DANGER_COLOUR);
  igPushStyleColor_Vec4(ImGuiCol_ButtonHovered, DANGER_HOVERED_COLOUR);
  igPushStyleColor_Vec4(ImGuiCol_ButtonActive, DANGER_ACTIVE_COLOUR);
  clicked = igButton(label, (ImVec2){width, 0});
  igPopStyleColor(3);
  return clicked;
}

/* amber while notice is set, such as when there's something new in it; whether it's open */
int BeginNoticeTab(const char *label, int notice) {
  int open;

  if (!notice) { return igBeginTabItem(label, 0, 0); }
  igPushStyleColor_Vec4(ImGuiCol_Tab, NOTICE_TAB_COLOUR);
  igPushStyleColor_Vec4(ImGuiCol_TabUnfocused, NOTICE_TAB_COLOUR);
  igPushStyleColor_Vec4(ImGuiCol_TabHovered, NOTICE_TAB_HOVERED_COLOUR);
  igPushStyleColor_Vec4(ImGuiCol_TabActive, NOTICE_TAB_OPEN_COLOUR);
  igPushStyleColor_Vec4(ImGuiCol_TabUnfocusedActive, NOTICE_TAB_OPEN_COLOUR);
  open = igBeginTabItem(label, 0, 0);
  igPopStyleColor(5);
  return open;
}

/* on the line the cursor's on, centred on framed text */
void DrawDot(ImVec4 colour, const char *tooltip) {
  ImVec2 at, size;
  float radius;

  igGetCursorScreenPos(&at);
  radius = igGetTextLineHeight() * DOT_SIZE;
  size = (ImVec2){2 * radius, igGetFrameHeight()};
  ImDrawList_AddCircleFilled(igGetWindowDrawList(), (ImVec2){at.x + radius, at.y + size.y / 2},
    radius, igGetColorU32_Vec4(colour), 0);
  igDummy(size);
  DrawTooltip(tooltip);
}

/* a greyed-out row saying something about the list, such as that it's empty */
void DrawLevelListNote(const char *text) {
  BeginLevelListRow();
  PushRowWideClip();
  igTextDisabled("%s", text);
  igPopClipRect();
}

/* whether the mouse is over the row whose first cell the cursor is at */
static int IsMouseOverRow(void) {
  ImVec2 at, window;
  float top, bottom;

  igGetCursorScreenPos(&at);
  igGetWindowPos(&window);
  top = at.y - LEVEL_LIST_CELL_PADDING.y;
  bottom = at.y + igGetFrameHeight() + LEVEL_LIST_CELL_PADDING.y;
  /* unclipped, as the clip is only the first cell's; and still hovered while one of the
     row's buttons is held, or the button would vanish before the click lands */
  return igIsWindowHovered(ImGuiHoveredFlags_AllowWhenBlockedByActiveItem)
    && igIsMouseHoveringRect((ImVec2){window.x, top}, (ImVec2){RowRightEdge(), bottom}, false);
}

/* a level's row, its first cell next, its text lined up with its buttons, lit
   while the mouse is over it; whether it is */
int BeginLevelListRow(void) {
  int is_hovered;

  igTableNextRow(0, 0);
  igTableNextColumn();
  is_hovered = IsMouseOverRow();
  if (is_hovered) {
    igTableSetBgColor(ImGuiTableBgTarget_RowBg1,
      igGetColorU32_Col(ImGuiCol_HeaderHovered, 0.35f), -1);
  }
  igAlignTextToFramePadding();
  return is_hovered;
}

/* the header row only names the columns, so it doesn't light up under the mouse */
static float ColumnWidth(const level_list_column *column) {
  if (!column->width) { return 0; }
  return column->width();
}

int BeginLevelListWithColumns(const char *id, const level_list_column *columns, int count) {
  int i;

  if (!BeginLevelList(id, count)) { return 0; }
  for (i = 0; i < count; i++) {
    igTableSetupColumn(columns[i].name, columns[i].flags, ColumnWidth(&columns[i]), 0);
  }
  return 1;
}

void DrawStillHeaderRow(void) {
  ImU32 header = igGetColorU32_Col(ImGuiCol_TableHeaderBg, 1.0f);

  igPushStyleColor_U32(ImGuiCol_HeaderHovered, header);
  igPushStyleColor_U32(ImGuiCol_HeaderActive, header);
  igTableHeadersRow();
  igPopStyleColor(2);
}

static void DrawTooltipIfCut(const char *text, float room) {
  if (TextWidth(text) > room) { DrawTooltip(text); }
}

void DrawTextShownWholeOnHover(const char *text) {
  ImVec2 room;

  igGetContentRegionAvail(&room);
  igTextUnformatted(text, 0);
  DrawTooltipIfCut(text, room.x);
}

void DrawGreyedTextShownWholeOnHover(const char *text) {
  ImVec2 room;

  igGetContentRegionAvail(&room);
  igTextDisabled("%s", text);
  DrawTooltipIfCut(text, room.x);
}

float LevelVersionColumnWidth(const char (*labels)[LEVEL_VERSION_LABEL_MAX], int count) {
  float widest, width;
  int i;

  widest = TextWidth(LEVEL_VERSION_HEADER);
  for (i = 0; i < count; i++) {
    width = TextWidth(labels[i]);
    if (width > widest) { widest = width; }
  }
  return widest;
}

void DrawLevelVersionLabel(const char *label) {
  if (!label[0]) { return; }
  igTextDisabled("%s", label);
  DrawTooltip("The version of Crash 1 N-Hanced the level editor last saved this level on.");
}

void EndLevelList(void) {
  igEndTable();
  igPopStyleVar(1);
  igSpacing();
}

/* a bordered box as wide as the window and as tall as what's drawn in it; returns
   0 if there's nothing to draw, else end it with EndCard */
int BeginCard(int id) {
  int is_drawn;

  igPushID_Int(id);
  igPushStyleVar_Vec2(ImGuiStyleVar_CellPadding, CARD_PADDING);
  is_drawn = igBeginTable("##card", 1, ImGuiTableFlags_BordersOuter, (ImVec2){0, 0}, 0);
  igPopStyleVar(1);
  if (!is_drawn) {
    igPopID();
    return 0;
  }
  igTableNextRow(0, 0);
  igTableNextColumn();
  igTableSetBgColor(ImGuiTableBgTarget_CellBg, igGetColorU32_Vec4(CARD_COLOUR), -1);
  return 1;
}

void EndCard(void) {
  igEndTable();
  igPopID();
}
