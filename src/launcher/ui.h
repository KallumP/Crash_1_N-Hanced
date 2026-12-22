#ifndef _LAUNCHER_UI_H_
#define _LAUNCHER_UI_H_

#include "command.h"

#ifdef __cplusplus
extern "C" {
#endif

/* text saying why something can't be done */
#define PROBLEM_COLOUR ((ImVec4){1.0f, 0.45f, 0.4f, 1.0f})
#define BUTTON_WIDTH 120.0f

extern void LoadLauncherFonts(void);
extern void SetLauncherStyle(void);
extern void DrawHeading(const char *text);
extern int DrawBigButton(const char *label);
extern float ButtonWidth(const char *text);
extern void DrawTooltip(const char *text);
extern float RightAlignedIndent(float width);
extern void BeginLabelled(const char *label, const char *tooltip);
extern int DrawLitButton(const char *label, int lit, float width);
extern void BeginToggles(void);
extern int DrawToggle(const char *label, int on, const char *tooltip);
extern void DrawGroupTitle(const char *title);
extern void DrawCommandOutput(const char *id, const background_command *c);
extern int BeginLevelList(const char *id, int columns);
extern void DrawLevelListGroup(const char *title);
/* a level's row, its first cell next, its text lined up with its buttons, lit
   while the mouse is over it; whether it is */
extern int BeginLevelListRow(void);
/* the same, for a row lines tall, such as one with a badge under its title */
extern int BeginLevelListRowOfLines(int lines);
extern void DrawLevelListNote(const char *text);
extern int DrawDangerButton(const char *label, float width);
extern int BeginNoticeTab(const char *label, int notice);
extern void DrawBadge(const char *text, ImVec4 colour, const char *tooltip);
extern void EndLevelList(void);
extern int BeginCard(int id);
extern void EndCard(void);

/* a box the player types into, with a button beside it */
typedef struct {
  const char *id;           /* the box's imgui id, as "##name" */
  const char *hint;         /* shown in the box while it's empty */
  const char *box_tooltip;  /* or 0 for none */
  float width;              /* the box's */
  int (*is_character)(int); /* the typed characters it keeps */
  const char *button;
  const char *button_tooltip;
  int needs_text;           /* the button is off while the box is empty */
} typed_field;

/* draws field with what's typed in text (size long); whether its button was
   clicked, or Enter pressed in the box */
extern int DrawTypedField(const typed_field *field, char *text, size_t size);

#ifdef __cplusplus
}
#endif

#endif /* _LAUNCHER_UI_H_ */
