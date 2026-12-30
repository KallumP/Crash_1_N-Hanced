#ifndef _PC_STANDIN_H_
#define _PC_STANDIN_H_

#include "common.h"
#include "ns.h"
#include "formats/tgeo.h"
#include "formats/svtx.h"
#include "formats/gool.h"

#include "standin_model.h"

#ifdef __cplusplus
extern "C" {
#endif

#define STANDIN_ANIM_TYPE   1  /* an animation's entry type */
#define STANDIN_COLOURED_ANIM_TYPE 20 /* its vertices have colours, not normals (gems), laid out the same */

/* a texture page's entry in the loaded level, or 0 if it hasn't the page */
typedef nsd_pte *(*standin_probe)(eid_t tpage);

extern int StandInLinkTextures(tgeo_header *header, standin_probe probe);

#define STANDIN_PAGES_MAX 8 /* texture pages a model can borrow */

extern int StandInMissingPages(tgeo_header *header, standin_probe probe, eid_t missing[STANDIN_PAGES_MAX]);
extern void StandInDrawBothSides(tgeo_header *header);
extern entry *StandInClosedModel(entry *model, const svtx_frame *frame);
/* where crash's feet are as he stands (his standing animation's lowest point), and his model's scale: a stand-in
   stands at this whatever he does, as his other animations go lower (his run's to -51) */
#define STANDIN_CRASH_FEET_Y -1
#define STANDIN_CRASH_SCALE  4800
#define STANDIN_CRASH_HEIGHT 163 /* his standing height, in his model's units */
#define STANDIN_WORLD_UNIT   4   /* a model unit at scale 1, in world units */
#define STANDIN_CRASH_HEIGHT_Y (STANDIN_CRASH_HEIGHT * STANDIN_CRASH_SCALE / STANDIN_WORLD_UNIT) /* in world units */

extern int32_t StandInFloorY(const svtx_frame *model, int32_t model_scale);
extern int32_t StandInAboveFloorY(const svtx_frame *frame, const svtx_frame *standing);
extern int StandInKeptAboveFloor(const char *model);
extern int32_t StandInLowLeapY(const svtx_frame *frame, const svtx_frame *standing);
extern int StandInLeapsLow(const char *model);
extern int StandInCentreShift(const char *model, const svtx_frame *pose, int32_t *dx, int32_t *dz);
extern int32_t StandInFloatY(const char *model, int32_t model_scale);
extern int32_t StandInFloatHeightY(const char *model);
extern uint32_t StandInSpriteTurn(const char *crash_anim, int crash_frame, int crash_frames);
#define STANDIN_BOB_FRAMES 64 /* a bob up and down, in frames */
#define STANDIN_SPIN_FLOAT_PERCENT 30 /* of crash's height, a spinning model floats clear of the floor */
#define STANDIN_PART_ONE 0x1000 /* a whole frame, as part of one (TWEEN_ONE) */

extern int32_t StandInSpriteFloatY(const char *code);
extern int32_t StandInBobY(const char *model, uint32_t frame, int32_t part);
#define STANDIN_SPIN_FRAMES 32 /* a spinning model's full turn, in frames: about a second */
#define STANDIN_TUMBLE_FRAMES 48 /* its turn end over end, in frames */
#define STANDIN_ROLL_FRAMES   40 /* its roll side over side, in frames */

typedef struct {
  uint32_t round; /* about its upright, 0x1000 a full turn */
  uint32_t over;  /* end over end */
  uint32_t roll;  /* side over side */
} standin_spin;

extern int StandInSpins(const char *model);
extern standin_spin StandInSpin(const char *model, uint32_t frame, int32_t part);
extern int32_t StandInMiddleY(const svtx_frame *pose);
extern int32_t StandInSpinLiftY(int32_t half_height, int32_t model_scale);
extern int32_t StandInHeightY(const svtx_frame *pose, int32_t model_scale);
extern int32_t StandInRestY(const svtx_frame *const *poses, int count, int32_t model_scale);
#define STANDIN_OBJECT_SCALE 0x1000 /* an object drawn at its own size, as crash is in a level */
#define STANDIN_SEAT_REACH 90000 /* how far from a carrier's middle a rider sits, in world units: mutant brio's shoulders */
extern int32_t StandInSeatY(const svtx_frame *pose, int32_t model_scale);
extern int32_t StandInAtScale(int32_t world_y, int32_t object_scale);
extern int32_t StandInTopY(int32_t height, int32_t float_y, int32_t spin_lift);
extern int32_t StandInModelMiddleY(int32_t top, int32_t float_y, int32_t spin_lift);
extern int32_t StandInHeadHeightLiftY(int32_t top);
extern gool_sprite_anim *StandInSpriteAnim(uint8_t *anims, size_t size, int idx);
extern gool_sprite_anim *StandInCodeSprite(entry *code, int idx);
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
extern int StandInRiderMove(const char *crash_anim);
/* in his spin itself, not the animation that ends it */
extern int StandInCrashSpins(const char *crash_anim);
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
#define STANDIN_MESH_SHARED_PERCENT 90 /* of one's triangles the other has, for a mesh to be the same */

extern int StandInMeshShift(standin_mesh to, standin_mesh from, int *shift);

/* a walk built from a pose, for a model with none of its own whose legs are pieces of their own (tawna) */
#define STANDIN_WALK_STEPS 16 /* frames */
#define STANDIN_WALK_SWING 30 /* degrees each way, from the hip */
#define STANDIN_WALK_BEND  40 /* degrees the knee bends as its leg comes forward */

extern int StandInWalkFrame(standin_mesh mesh, const svtx_frame *pose, int step, svtx_frame *walked);
extern const char *StandInBuiltWalkPose(const char *anim);
#define STANDIN_RETARGET_VERTICES_MAX 1024
#define STANDIN_FRAME_WORDS ((sizeof(svtx_frame) + STANDIN_RETARGET_VERTICES_MAX*sizeof(svtx_vertex) + 3) / 4)
#define STANDIN_RETARGET_NEAREST 4 /* partnered vertices a vertex without one moves with */

extern int StandInRetargetFrame(standin_mesh to, standin_mesh from, int shift, const svtx_frame *pose,
  const svtx_frame *frame, svtx_frame *retargeted);

extern void StandInAnimName(const char *anim, char name[STANDIN_NAME_LENGTH+1]);
extern int StandInAnimFrames(const char *anim, int count, int *first, int *step);
extern int StandInTimedMove(const char *model, int move);
/* how long a model's been at a move, in game frames: a jump and a fall are one move, in the air */
typedef struct {
  int move, at, rising, sprang;
  uint32_t now;
} standin_clock;

extern int StandInMoveInAir(const char *model, int move, const char *crash_anim, int on_floor);
extern int StandInHasOwnFall(const char *model);
extern int StandInHasOwnClock(const char *model, int move);
extern void StandInClockTick(standin_clock *clock, int move, int rising, uint32_t now);
extern int StandInAirFrame(const standin_clock *clock, int jump_frames, int fall_frames, int *move);
extern int StandInSpinFrame(int at, int frames);
extern int StandInOnceFrame(int at, int frames);
extern int StandInModelSize(const char *model);
extern int StandInModelPace(const char *model);
extern int StandInDrawnWithOwnModel(const char *model);

#define STANDIN_QUARTER_TURN 0x400 /* of a full turn's 0x1000 */

extern uint32_t StandInModelTurn(const char *model);
extern int StandInMoveFrame(int move, int crash_frame, int crash_count, const int *counts, int run_length,
  uint32_t frames, int *step);

struct _gool_object;
extern int StandInDraw(entry *crash_anim, int crash_frame, void *ot, struct _gool_object *obj);
extern int StandInTakesPlaceOf(int player_idx);
extern void StandInDrawAs(int player_idx, entry *crash_anim, int crash_frame, void *ot, struct _gool_object *obj);
extern void StandInDrawRiding(int player_idx, entry *crash_anim, int crash_frame, void *ot, struct _gool_object *obj);
extern int32_t StandInPlayerTopY(int player_idx);
extern int32_t StandInCarrierSeatY(int player_idx, entry *crash_anim, int crash_frame,
  const struct _gool_object *obj);
extern int32_t StandInRiderBottomY(int player_idx);
extern int32_t StandInLiftToHeadY(int player_idx);
extern int32_t StandInShownTopY(struct _gool_object *obj);
extern int32_t StandInShownMiddleY(struct _gool_object *obj);
/* a move's run of animations: each one's frames played, the first, and each step on (1) or back (-1) */
typedef struct {
  int length;
  int counts[STANDIN_RUN_MAX];
  int firsts[STANDIN_RUN_MAX];
  int steps[STANDIN_RUN_MAX];
} standin_run;

extern int StandInShownItem(int move, int crash_frame, int crash_count, const standin_run *run, uint32_t frames,
  int *step);
extern int StandInRunItem(const standin_run *run, int at, int *step);
extern int StandInRunLength(const standin_run *run);
extern void StandInForgetLevel(void);
extern void StandInForgetScreen(void);
extern int StandInIsAnim(const entry *en);
extern void StandInDrawPart(int32_t part);

#ifdef __cplusplus
}
#endif

#endif /* _PC_STANDIN_H_ */
