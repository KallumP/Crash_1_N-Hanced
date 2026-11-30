#ifndef _PC_STANDIN_H_
#define _PC_STANDIN_H_

#include "common.h"
#include "ns.h"
#include "formats/tgeo.h"
#include "formats/svtx.h"
#include "formats/gool.h"

/*
 * a stand-in (pc): another model from the game drawn in a player's place,
 * borrowed from the level it's in. it's an animation (an SVTX entry, whose
 * frames name the model they're drawn with), and the level it's taken from
 */
#define STANDIN_NAME_LENGTH 5 /* an entry's name: WillG, BD10V */
#define STANDIN_ANIM_SUFFIX 'V'
#define STANDIN_CODE_SUFFIX 'C' /* an object's code entry: FruiC */
#define STANDIN_NO_SPRITE   -1
#define STANDIN_SPRITE_MAX  99
#define STANDIN_ANIM_TYPE   1  /* an animation's entry type */
#define STANDIN_COLOURED_ANIM_TYPE 20 /* one whose vertices have colours, not normals (gems); its frames lay out the same */

/* or a sprite: one of an object's animations, named by its code entry (FruiC#0@09, a wumpa) */
typedef struct {
  char anim[STANDIN_NAME_LENGTH+1]; /* "" for crash himself; the code entry, for a sprite */
  uint32_t lid;
  int sprite;                       /* the object's animation, for a sprite; else STANDIN_NO_SPRITE */
} player_model;

extern int StandInParseModel(const char *value, player_model *model);
extern int StandInIsCrash(const player_model *model);
extern int StandInIsSprite(const player_model *model);
extern int StandInModelsEqual(const player_model *a, const player_model *b);

#define STANDIN_VALUE_MAX 16 /* a setting's value: crash, BD10V@09 */

extern void StandInFormatModel(const player_model *model, char value[STANDIN_VALUE_MAX]);

/* a texture page's entry in the loaded level, or 0 if it hasn't the page */
typedef nsd_pte *(*standin_probe)(eid_t tpage);

extern int StandInLinkTextures(tgeo_header *header, standin_probe probe);

#define STANDIN_PAGES_MAX 8 /* texture pages a model can borrow */

extern int StandInMissingPages(tgeo_header *header, standin_probe probe, eid_t missing[STANDIN_PAGES_MAX]);
extern void StandInDrawBothSides(tgeo_header *header);
extern entry *StandInClosedModel(entry *model, const svtx_frame *frame);
/* where crash's feet are as he stands (his standing animation's lowest point), and the scale of his
   model's units. the game draws his other animations lower (his run's lowest points are down to -51),
   but a stand-in stands at this whatever he does: following those sank it as he ran */
#define STANDIN_CRASH_FEET_Y -1
#define STANDIN_CRASH_SCALE  4800
#define STANDIN_CRASH_HEIGHT 163 /* his standing height, in his model's units */
#define STANDIN_WORLD_UNIT   4   /* a model unit at scale 1 in world units, measured on screen with a floated sprite */

extern int32_t StandInFloorY(const svtx_frame *model, int32_t model_scale);
extern int32_t StandInAboveFloorY(const svtx_frame *frame, const svtx_frame *standing);
extern int StandInKeptAboveFloor(const char *model);
extern int StandInCentreShift(const char *model, const svtx_frame *pose, int32_t *dx, int32_t *dz);
extern int32_t StandInFloatY(const char *model, int32_t model_scale);
extern int32_t StandInSpriteFloatY(const char *code);
#define STANDIN_BOB_FRAMES 64 /* a bob up and down, in frames */
#define STANDIN_PART_ONE 0x1000 /* a whole frame, as part of one (TWEEN_ONE) */

extern int32_t StandInBobY(const char *model, uint32_t frame, int32_t part);
#define STANDIN_SPIN_FRAMES 32 /* a spinning model's full turn, in frames: about a second */
#define STANDIN_TUMBLE_FRAMES 48 /* and its turn end over end, at once */
#define STANDIN_ROLL_FRAMES   40 /* and its roll, side over side */

typedef struct {
  uint32_t round; /* about its upright, 0x1000 a full turn */
  uint32_t over;  /* end over end */
  uint32_t roll;  /* side over side */
} standin_spin;

extern int StandInSpins(const char *model);
extern standin_spin StandInSpin(const char *model, uint32_t frame, int32_t part);
extern int32_t StandInMiddleY(const svtx_frame *pose);
extern int32_t StandInSpinLiftY(int32_t half_height, int32_t model_scale);
extern gool_sprite_anim *StandInSpriteAnim(uint8_t *anims, size_t size, int idx);
extern int StandInModelAnims(uint8_t *pages, size_t size, eid_t model, eid_t *anims, int most);

#define STANDIN_ANIMS_MAX 64 /* animations kept of a model's, for its moves */

/* what crash is doing, from his animation, for a character to do too */
#define STANDIN_MOVE_IDLE  0
#define STANDIN_MOVE_RUN   1
#define STANDIN_MOVE_JUMP  2
#define STANDIN_MOVE_FALL  3
#define STANDIN_MOVE_SPIN  4
#define STANDIN_MOVE_DEATH 5
#define STANDIN_MOVE_COUNT 6

extern int StandInCrashMove(const char *crash_anim);
#define STANDIN_RUN_MAX 8 /* animations a move plays in turn */

extern const char *StandInCharacterAnim(const char *model, int move, int step);

#define STANDIN_CHARACTER_ANIMS_MAX (STANDIN_MOVE_COUNT * STANDIN_RUN_MAX)

extern int StandInCharacterAnims(const char *model, char names[][STANDIN_NAME_LENGTH+1]);

/* two models of one mesh, numbered apart (papu papu's walk's model is his other ones' with its first 6
   vertices taken out, and its back patched its own way): an animation of one can be drawn on the other */
typedef struct {
  const tgeo_polygon *polys;
  int count;
} standin_mesh;

#define STANDIN_SHIFT_MAX 16

extern int StandInMeshShift(standin_mesh to, standin_mesh from, int *shift);

/* a walk built from a pose, for a model with none of its own whose legs are pieces of their own (tawna) */
#define STANDIN_WALK_STEPS 16 /* frames */
#define STANDIN_WALK_SWING 30 /* degrees each way, from the hip */
#define STANDIN_WALK_BEND  40 /* degrees the knee bends as its leg comes forward */

extern int StandInWalkFrame(standin_mesh mesh, const svtx_frame *pose, int step, svtx_frame *walked);
extern const char *StandInBuiltWalkPose(const char *anim);
#define STANDIN_RETARGET_VERTICES_MAX 1024
#define STANDIN_RETARGET_NEAREST 4 /* partnered vertices a vertex without one moves with */

extern int StandInRetargetFrame(standin_mesh to, standin_mesh from, int shift, const svtx_frame *pose,
  const svtx_frame *frame, svtx_frame *retargeted);

extern void StandInAnimName(const char *anim, char name[STANDIN_NAME_LENGTH+1]);
extern int StandInAnimFrames(const char *anim, int count, int *first, int *step);
extern int StandInTimedMove(const char *model, int move);
extern int StandInModelSize(const char *model);
extern int StandInModelPace(const char *model);
extern int StandInDrawnWithOwnModel(const char *model);

#define STANDIN_QUARTER_TURN 0x400 /* of a full turn's 0x1000 */

extern uint32_t StandInModelTurn(const char *model);
extern int StandInMoveFrame(int move, int crash_frame, int crash_count, const int *counts, int run_length,
  uint32_t frames, int *step);

struct _gool_object;
extern int StandInDraw(entry *crash_anim, int crash_frame, void *ot, struct _gool_object *obj);
/* a move's run of animations: each one's frames played, the first, and each step on (1) or back (-1) */
typedef struct {
  int length;
  int counts[STANDIN_RUN_MAX];
  int firsts[STANDIN_RUN_MAX];
  int steps[STANDIN_RUN_MAX];
} standin_run;

extern int StandInShownItem(int move, int crash_frame, int crash_count, const standin_run *run, uint32_t frames,
  int *step);
extern void StandInForgetLevel(void);
extern int StandInIsAnim(const entry *en);
extern void StandInDrawPart(int32_t part);

extern int StandInLevelShowsModels(uint32_t lid);

#endif /* _PC_STANDIN_H_ */
