#ifndef _LAUNCHER_MODEL_LIST_H_
#define _LAUNCHER_MODEL_LIST_H_

#include "pc/standin.h"

/* the models a player can be drawn as, by name, for the launcher's customization popup */
typedef struct {
  const char *group; /* the heading it's listed under */
  const char *name;
  const char *value; /* its setting's value (StandInParseModel) */
  const char *kind;  /* the tab it's on under its heading; 0 if the heading has none */
} model_choice;

extern const model_choice model_list[];
extern const int model_list_count;

extern int ModelListFind(const player_model *model);

#define MODEL_LIST_HEADINGS_MAX 8

extern int ModelListIsCrashHeading(const char *heading);
extern int ModelListFirst(const char *heading, int game);
extern int ModelListHeadings(const char *headings[MODEL_LIST_HEADINGS_MAX]);
extern int ModelListHeadingOf(const player_model *model, const char *headings[], int count);
#define MODEL_LIST_KINDS_MAX 4
#define MODEL_LIST_NAME_MAX  64

extern int ModelListKinds(const char *heading, const char *kinds[MODEL_LIST_KINDS_MAX]);
extern const char *ModelListKindOf(const player_model *model);
extern const char *ModelListName(const player_model *model, char text[MODEL_LIST_NAME_MAX]);

#endif /* _LAUNCHER_MODEL_LIST_H_ */
