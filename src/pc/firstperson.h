#ifndef _PC_FIRSTPERSON_H_
#define _PC_FIRSTPERSON_H_

#include "common.h"
#include "geom.h"
#include "gfx.h"
#include "gool.h"
#include "gfx/gldepth.h"
#include "settings.h"
#include "tween.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * first person (pc): with the first_person setting on, a level is drawn from
 * player one's eyes; with third_person, from behind his head (thirdperson.h).
 * either way it's seen through the eye: his look is the camera. the game keeps
 * its own camera for everything else: which part of the level is loaded and
 * drawn, and what its objects do
 */
/* above his feet: 2.1 boxes, just over his head fur */
#define FIRST_PERSON_EYE_HEIGHT 0x34800
/* how far up or down he looks: 79 degrees, short of straight up */
#define FIRST_PERSON_PITCH_MAX  0x380

/* which way the eye looks, in 12 bit angles as a camera's rot: yaw its x, pitch its y (up is positive) */
typedef struct {
  int32_t yaw;
  int32_t pitch;
} first_person_look;

/* the sensitivity a pixel of mouse movement turns the look one angle unit at: 0.09 degrees */
#define FIRST_PERSON_MOUSE_SENSITIVITY SETTINGS_LOOK_SENSITIVITY_DEFAULT

/* mouse movement not yet turned into look: under a whole angle unit each way */
typedef struct {
  int32_t carried_x;
  int32_t carried_y;
} first_person_mouse;

/* a stick's axis runs -32768 to 32767 */
#define FIRST_PERSON_STICK_REST 8000  /* a stick this near its centre is at rest */
#define FIRST_PERSON_STICK_FULL 32767
/* angle units a game frame pushed all the way, at the default sensitivity: 180 degrees a second */
#define FIRST_PERSON_STICK_TURN 68
#define FIRST_PERSON_STICK_SENSITIVITY SETTINGS_LOOK_SENSITIVITY_DEFAULT

/* what the game is showing, as far as first and third person go */
typedef struct {
  int setting_on;
  int in_level;  /* not the title, its map, the intro or a level's end screen */
  int cam_mode;  /* the camera path's */
  int death_cam; /* the camera circles a player who was spun to death */
  int in_demo;
} first_person_scene;

extern int FirstPersonApplies(const first_person_scene *scene);
extern vec FirstPersonEye(const vec *player_trans);
extern first_person_look FirstPersonFlatLookAlong(const ang *camera_rot);
extern void FirstPersonTurn(
  first_person_look *look,
  int32_t yaw_turn,
  int32_t pitch_turn);
extern ang FirstPersonViewRot(const first_person_look *look);
/*
 * v as it is looking level along yaw 0 (ahead is -z), tilted by the view's
 * pitch then turned by its yaw
 */
extern vec FirstPersonTurnedWithView(const vec *v, const ang *view_rotation);
extern int FirstPersonPlayerTurnsLook(int applies, int game_paused, int replay_playing);
/* placed: put somewhere (a spawn, a checkpoint, a warp), not walked there */
extern int FirstPersonLookStartsAgain(int applied_before, int player_was_placed);
/* how far a spin turns the view each way, in angle units: about a quarter of a degree */
#define FIRST_PERSON_SPIN_SHAKE 3
/* shakes only the view: he still moves by the look itself */
extern first_person_look FirstPersonShaken(
  const first_person_look *look,
  int spinning,
  uint32_t frame);
extern void FirstPersonMouseLook(first_person_look *look, first_person_mouse *mouse,
  int32_t moved_x, int32_t moved_y, uint32_t sensitivity);
extern void FirstPersonStickLook(
  first_person_look *look,
  int32_t stick_x,
  int32_t stick_y,
  uint32_t sensitivity);
extern int FirstPersonCameraFollows(int manually_controlled_camera, int player_idx);
/* on the hog levels crash and his hog are one model: it's drawn, as his hog alone (ride.h) */
extern int FirstPersonHidesPlayer(
  int first_person_camera,
  int player_idx,
  int model_has_hog);

/*
 * his snout: in place of his model, the snout of his standing one is drawn
 * from behind and above, low in the view
 */
/* another character's model has its own face */
extern int FirstPersonShowsSnout(int setting_on, int model_is_crash);
/*
 * where the eye is in his standing model, in its units from between his feet:
 * his nose's tip is 116 up, 58 forward
 */
#define FIRST_PERSON_FACE_ACROSS  -4
#define FIRST_PERSON_FACE_UP      146
#define FIRST_PERSON_FACE_FORWARD 6
/* his face is 22 forward: a polygon with a corner this far forward is his snout's */
#define FIRST_PERSON_SNOUT_FROM   30
extern int FirstPersonPolygonIsOfSnout(
  const svtx_frame *standing, const tgeo_polygon *polygon);
#define FIRST_PERSON_MODEL_UNIT   1200   /* one of his model's units, in the level's */
#define FIRST_PERSON_MODEL_SCALE  0x1000 /* an object's scale at its model's own size */
/* from behind and above his snout looks short, so it's drawn longer, front to back */
#define FIRST_PERSON_SNOUT_STRETCH_PERCENT 150
extern tween_pose FirstPersonSnoutModelPose(const vec *eye, const ang *view_rotation);
/* how far up that view is tipped from the camera's, to bring his snout in: 7 degrees */
#define FIRST_PERSON_SNOUT_TILT   80
/*
 * his snout bobs as he moves: it dips by a share of how far his nose's tip is below
 * its highest in the animation he's showing. It only dips, as rising would lift its
 * base off the bottom of the view
 */
#define FIRST_PERSON_SNOUT_TIP    214 /* his nose's tip, of his own model's vertices */
#define FIRST_PERSON_DIP_PERCENT  15
/* so his nose stays in view */
#define FIRST_PERSON_DIP_MAX      (10 * FIRST_PERSON_MODEL_UNIT)
/* how far down, in the level's units; the frames are an animation's, of his own model */
extern int32_t FirstPersonSnoutDip(svtx_frame *const *frames, int frame_count, int shown);

/*
 * a crate's model has no back: the game's camera never sees it. seen through
 * the eye a crate is drawn a second time turned half way round, so its front
 * is its back too
 */
extern int FirstPersonDrawsBackOf(int manually_controlled_camera, int gool_type);
/*
 * the boulder levels' pillars have only the side their own camera, looking
 * back at the player, sees: through the eye, looking ahead, it's the other
 */
#define FIRST_PERSON_PILLAR_CODE "PoPlC"
extern int FirstPersonDrawsBackOfPillar(
  int manually_controlled_camera,
  lid_t lid,
  const char *code);
extern ang FirstPersonTurnedRound(const ang *rot);
extern int32_t FirstPersonControlYaw(
  int manually_controlled_camera,
  int player_idx,
  const first_person_look *look,
  int32_t camera_yaw);

/*
 * seen through his eyes a wumpa fruit in the level glows (gfx/halo.h), so it's
 * easy to find. one on the screen's plane is the hud's, or on its way there
 */
typedef struct {
  const char *code;  /* its gool code's name */
  int shows_fruit;   /* of that code's sprites, it's the fruit's */
  uint32_t status_b;
} first_person_sprite;

extern int FirstPersonGlows(int first_person_camera, const first_person_sprite *sprite);

/*
 * how far the screen is from the eye, in the units a level's fov gives it
 * (288, its widest, to 960): 77 degrees across, where a level made to be seen
 * from far off can be as narrow as 30
 */
#define FIRST_PERSON_SCREEN_PROJ 320

/*
 * a level's sky is two colours, split at a row of the picture its own camera
 * suits. through the eye the split is on the horizon: the row, of the
 * picture's rows, a look's pitch puts it on. a row is 8/5 as tall as a column
 * is wide, as the camera scales what it draws (GfxUpdateMatrices)
 */
#define FIRST_PERSON_ROW_SCALE_NUM 5
#define FIRST_PERSON_ROW_SCALE_DEN 8
extern int FirstPersonHorizonRow(int32_t pitch, uint32_t screen_proj, int rows);
extern int FirstPersonSkySplitRow(
  int manually_controlled_camera,
  int levels_own_row,
  int32_t pitch,
  uint32_t screen_proj,
  int rows);

/* nothing nearer the eye than where the depth buffer starts is drawn: a sixth of a box */
#define FIRST_PERSON_NEAR GL_DEPTH_NEAR

/*
 * in the game (firstperson_game.cpp). while it applies, the eye stands in for
 * the camera from the game frame's FirstPersonGameUpdate until
 * FirstPersonGameGiveCameraBack, so the frame, and the frames between, are
 * drawn from it; the game's own camera moves on from where it was
 */
extern void FirstPersonGameUpdate(void);
extern void FirstPersonGameLookAround(void);
extern void FirstPersonGameGiveCameraBack(void);
/* a frame between game frames is drawn from it */
extern void FirstPersonGameTweenCamera(int32_t alpha, tween_pose *drawn);
extern const cam_state *FirstPersonGameOwnCamera(void);
extern int FirstPersonGameApplies(void);
extern int FirstPersonGameManuallyControlledCamera(void);
extern int FirstPersonGameSkySplitRow(int levels_own_row, int rows);
extern int FirstPersonGameHidesPlayer(gool_object *obj);
/* in third person: player one with the camera inside him, or what's between the camera and him */
extern int FirstPersonGameLeavesOut(gool_object *obj);
/* in the hidden player's place */
extern void FirstPersonGameDrawSnout(gool_object *obj, void *ot);
extern int FirstPersonGameDrawsOnlyMount(gool_object *obj);
extern void FirstPersonGameDrawBackOf(svtx_frame *frame, void *ot, gool_object *obj);
/* round the sprite GoolSpriteTransform has just drawn */
extern void FirstPersonGameDrawGlow(gool_object *obj, void *ot);
extern int32_t FirstPersonGameControlYaw(gool_object *obj, int32_t camera_yaw);

#ifdef __cplusplus
}
#endif

#endif /* _PC_FIRSTPERSON_H_ */
