#ifndef _PC_STANDIN_H_
#define _PC_STANDIN_H_

#include "common.h"
#include "ns.h"
#include "formats/tgeo.h"
#include "formats/svtx.h"

/*
 * a stand-in (pc): another model from the game drawn in a player's place,
 * borrowed from the level it's in. it's an animation (an SVTX entry, whose
 * frames name the model they're drawn with), and the level it's taken from
 */
#define STANDIN_NAME_LENGTH 5 /* an entry's name: WillG, BD10V */
#define STANDIN_ANIM_SUFFIX 'V'

typedef struct {
  char anim[STANDIN_NAME_LENGTH+1]; /* "" for crash himself */
  uint32_t lid;
} player_model;

extern int StandInParseModel(const char *value, player_model *model);
extern int StandInIsCrash(const player_model *model);

#define STANDIN_VALUE_MAX 16 /* a setting's value: crash, BD10V@09 */

extern void StandInFormatModel(const player_model *model, char value[STANDIN_VALUE_MAX]);

/* a texture page's entry in the loaded level, or 0 if it hasn't the page */
typedef nsd_pte *(*standin_probe)(eid_t tpage);

extern int StandInLinkTextures(tgeo_header *header, standin_probe probe);

#define STANDIN_PAGES_MAX 8 /* texture pages a model can borrow */

extern int StandInMissingPages(tgeo_header *header, standin_probe probe, eid_t missing[STANDIN_PAGES_MAX]);
extern void StandInDrawBothSides(tgeo_header *header);
extern entry *StandInClosedModel(entry *model, const svtx_frame *frame);

struct _gool_object;
extern int StandInDraw(void *ot, struct _gool_object *obj);
extern void StandInForgetLevel(void);

#endif /* _PC_STANDIN_H_ */
