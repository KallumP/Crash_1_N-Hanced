#ifndef _PC_STANDIN_MODEL_H_
#define _PC_STANDIN_MODEL_H_

#include "common.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * a stand-in: another model from the game drawn in a player's place,
 * borrowed from the level it's in. it's an animation (an SVTX entry, whose
 * frames name the model they're drawn with), and the level it's taken from
 */
#define STANDIN_NAME_LENGTH 5 /* an entry's name: WillG, BD10V */
#define STANDIN_ANIM_SUFFIX 'V'
#define STANDIN_CODE_SUFFIX 'C' /* an object's code entry: FruiC */
#define STANDIN_NO_SPRITE   -1
#define STANDIN_SPRITE_MAX  99

#define STANDIN_CRASH_1 1
#define STANDIN_CRASH_2 2
#define STANDIN_CRASH_3 3

/* what a player looks like: crash, an animation, or a sprite (one of an object's animations, named by its code
   entry: FruiC#0@09), and the level it's from: one of crash 1's, or of crash 2's or 3's (Si12V@c3:02), read from
   the player's own discs */
typedef struct {
  char anim[STANDIN_NAME_LENGTH+1]; /* "" for crash himself; the code entry, for a sprite */
  uint32_t lid;                     /* for crash 2 or 3, its level file's number */
  int sprite;                       /* the object's animation, for a sprite; else STANDIN_NO_SPRITE */
  int game;                         /* STANDIN_CRASH_1, 2 or 3 */
} player_model;

extern int StandInParseModel(const char *value, player_model *model);
extern int StandInIsCrash(const player_model *model);
extern int StandInIsSprite(const player_model *model);
extern int StandInIsSequel(const player_model *model);
extern player_model StandInGhostModel(const player_model *own);
extern player_model StandInSlideModel(const player_model *own);
extern int StandInModelsEqual(const player_model *a, const player_model *b);
extern void StandInSequelLevelPath(const player_model *model, char *path, size_t size);

#define STANDIN_VALUE_MAX 16 /* a setting's value: crash, BD10V@09 */

extern void StandInFormatModel(const player_model *model, char value[STANDIN_VALUE_MAX]);

#ifdef __cplusplus
}
#endif

#endif /* _PC_STANDIN_MODEL_H_ */
