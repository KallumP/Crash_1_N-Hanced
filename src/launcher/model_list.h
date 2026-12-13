#ifndef _LAUNCHER_MODEL_LIST_H_
#define _LAUNCHER_MODEL_LIST_H_

#include "pc/standin.h"

#ifdef __cplusplus
extern "C" {
#endif

/* the models a player can be drawn as, by name, for the launcher's customization popup */
typedef struct {
  const char *group; /* the heading it's listed under */
  const char *name;
  const char *value; /* its setting's value (StandInParseModel) */
} model_choice;

extern const model_choice model_list[];
extern const int model_list_count;

extern int ModelListFind(const player_model *model);

#define MODEL_LIST_HEADINGS_MAX 8

extern int ModelListIsCrashHeading(const char *heading);
extern int ModelListHeadings(const char *headings[MODEL_LIST_HEADINGS_MAX]);
extern int ModelListHeadingOf(const player_model *model, const char *headings[], int count);
extern const char *ModelListName(const player_model *model, char code[STANDIN_VALUE_MAX]);

#ifdef __cplusplus
}
#endif

#endif /* _LAUNCHER_MODEL_LIST_H_ */
