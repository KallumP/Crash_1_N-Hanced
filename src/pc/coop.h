#ifndef _PC_COOP_H_
#define _PC_COOP_H_

#include "common.h"
#include "geom.h"
#include "gool.h"
#include "pad.h"
#include "outfit.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * local multiplayer (pc): with the two_players setting on, a second crash
 * plays beside the first, from the same crash program, on pad 2
 */
#define COOP_NOT_A_PLAYER    -1      /* CoopPlayerIndex of any other object */
#define COOP_PLAYER_ONE      0       /* player one's index in players: crash */
#define COOP_PLAYER_TWO      1       /* player two's index in players */
#define COOP_BESIDE_DISTANCE 0x32000 /* how far beside player one he starts: two boxes */
#define COOP_BESIDE_STEP     0xC800  /* how much nearer each try with no floor is: half a box */
#define COOP_CAMERA_EASE     8       /* the aim closes 1/8 of its lag a frame */
#define COOP_ZONES_TO_QUERY_MAX 16  /* a zone's 8 neighbors, the camera's and a player's own */
#define COOP_FRAME_REACH_PERCENT 60  /* the follow camera frames across from its aim at most this share of its distance
                                        from it, so the player it follows stays well inside the screen */

/* what the game reads to decide a hit can't hurt a crash (GoolFindNearestObject) */
#define COOP_INVINCIBLE_STATE_FIRST 2 /* invincibility_state, from this... */
#define COOP_INVINCIBLE_STATE_LAST  4 /* ...to this */
#define COOP_HIT_PROOF_STATUS       2 /* status_c */

/*
 * where player two starts at a spawn where beside player one is a wall or the
 * like: in that level, when player one spawns within a box of one, two starts at
 * one plus two
 */
#define COOP_SPOT_REACH 0x19000

typedef struct {
  int lid;
  vec one; /* where player one spawns */
  vec two; /* player two's offset from him */
} coop_spawn_spot;

typedef struct {
  gool_object *followed; /* 0 with no one to ease from; never read through: his slot may be freed */
  vec aim;
  vec lag;               /* how far the aim still trails him */
} coop_camera;

/*
 * a spun enemy flies off and hits the nearest enemy or box within two boxes
 * (the FLING event, which only flung enemies send). in co-op the other player
 * can be that target, as for any enemy's hit; never the one who spun it, as
 * it flies off from him
 */
typedef struct {
  int spinner[GOOL_OBJECT_COUNT]; /* each object slot's, or COOP_NOT_A_PLAYER */
} coop_spinners;

/*
 * a crash dying hides the level, leaving him on black, until the level
 * restarts. in co-op the other plays on, so the level stays in view
 */
#define COOP_DYING_STATE_FLAG 0x20 /* state_flags of a player's dying states */
/* crash's state riding an end pad (a level's or a bonus round's) out of the level: it has
   the dying flag, but waits for the level to go from view, so both players leave */
#define COOP_END_PAD_STATE    32

typedef struct {
  uint32_t before_death; /* the display flags while no one was dying */
} coop_view;

/* who waits to respawn (coop_respawn.h) */
typedef struct {
  int waiting[GOOL_PLAYER_COUNT];
  uint32_t due_at[GOOL_PLAYER_COUNT]; /* a frames_elapsed */
  uint32_t last_run[GOOL_PLAYER_COUNT]; /* the frames_elapsed of the last frame the game ran while he waited */
} coop_respawns;

typedef struct {
  vec trans;
  uint32_t status_a;
  int32_t heading; /* target_rot.x */
} coop_player_before;

/* as an object's script found the players, to tell what it did to them */
typedef struct {
  coop_player_before player[GOOL_PLAYER_COUNT];
  vec platform_trans;
} coop_players_before;

/* how near a player an object keeps its collision bound: five boxes to a side, seven up or down */
#define COOP_NEAR_RANGE_XZ   0x7D000
#define COOP_NEAR_RANGE_Y    0xAF000

extern gool_object *players[GOOL_PLAYER_COUNT];
extern coop_camera coop_cam;
extern coop_spinners spun_by;
extern coop_respawns respawns;

extern int CoopPlayerIndex(gool_object *obj);
extern int CoopIsPlayer(gool_object *obj);
extern gool_object *CoopPlayerOf(gool_object *obj);
extern int CoopPlayerInPlay(int idx);
extern int CoopPlayerInLevel(int idx);
extern entry *CoopOwnZone(gool_object *obj);
extern int CoopStaysLoaded(gool_object *obj);
extern gool_object *CoopPlayersOwn(gool_object *obj, gool_object *stored);
extern int CoopKeepsLight(gool_object *holder, gool_object *writer, uint32_t value);
extern gool_object *CoopLightHolder(gool_object *light, gool_object *kept);
extern int CoopAddZone(entry **zones, int count, entry *zone);
extern int CoopZonesToQuery(gool_object *obj, entry **zones);
extern entry *CoopZoneAt(gool_object *obj, vec *v);
extern gool_colors *CoopZoneColors(gool_object *obj, zone_header *header);
extern int CoopPlayerTweenSlot(int idx);
extern int CoopObjectPadPort(gool_object *obj);
extern int CoopObjectIsOnHud(gool_object *obj);
extern pad CoopObjectPad(gool_object *obj);
extern gool_object *CoopNearestPlayer(vec *trans);
extern int CoopObjectNearAnyPlayer(gool_object *obj);
extern int CoopObjectCanTouchPlayer(gool_object *obj, int player_idx);
extern void CoopAimAtAPlayer(gool_object *obj);
extern int CoopIsSlider(const char *code, int subtype);
extern void CoopAimSliderAtOwnPlayer(gool_object *slider);
extern int CoopSliderIdles(gool_object *slider);
extern void CoopNoteStoodOn(gool_object *obj, gool_object *top);
extern void CoopNotePlayers(gool_object *platform, coop_players_before *before);
extern void CoopCarryRiders(gool_object *platform, const coop_players_before *before);
extern int CoopMaySaveLevelState(gool_object *obj);
extern gool_object *CoopTokenKeeper(const char *sender_code, gool_object *collector,
  uint32_t event);
extern void CoopCameraReset(coop_camera *camera);
extern vec CoopCameraStep(coop_camera *camera, gool_object *followed);
extern vec CoopCameraAim(coop_camera *camera, vec *camera_trans);
extern int32_t CoopFramedX(vec *aim, vec *camera_trans);
extern int CoopPlayerTwoJoins(int two_players, int on_title, int in_demo);
extern int CoopScreenShowsOutfits(int lid, int title_screen);
extern int CoopDrawnAsPlayer(gool_object *obj, gool_object *follower);
extern int CoopPlayerTwoCarries(int two_players, int lid, int in_demo);
extern pad CoopRidePad(pad rider, pad carrier);
extern vec CoopSpawnBeside(vec player_one_spot, int (*has_floor)(vec *trans));
extern const coop_spawn_spot *CoopSpawnSpot(const coop_spawn_spot *spots, int count,
  int lid, vec player_one_spot);
extern vec CoopPlayerTwoSpawn(const coop_spawn_spot *spots, int count, int lid,
  vec player_one_spot, int (*has_floor)(vec *trans));
extern int CoopFloorAt(const vec *place, int32_t *floor_height);
extern int CoopFloorBelow(vec *trans);
extern vec CoopSpawnTwoBeside(vec one);
extern const crash_outfit *CoopOutfitOf(int player_idx);
extern int CoopShownPlayer(gool_object *obj);
extern const crash_outfit *CoopPlayerOutfit(gool_object *obj);
extern int CoopIsCarried(gool_object *obj);
extern pad CoopPlayerPad(gool_object *obj);
extern void CoopSpinnersClear(coop_spinners *spinners);
extern int CoopSpinnerOf(const coop_spinners *spinners, int slot);
extern void CoopForgetSpinner(coop_spinners *spinners, int slot);
extern void CoopKeepSpinner(coop_spinners *spinners, int slot, gool_object *sender,
  uint32_t event, uint32_t category, int taken);
extern int CoopPlayerTakesHit(gool_object *player);
extern gool_object *CoopFlungTarget(int friendly_fire, const coop_spinners *spinners,
  int slot, gool_object *flung, int32_t found_dist);
extern uint32_t CoopFlungEventFor(const coop_spinners *spinners, int sender_slot,
  gool_object *recipient, uint32_t event);
extern int CoopPlayerIsDying(gool_object *player);
extern void CoopRespawnsClear(coop_respawns *waits);
extern int CoopOneDiesWhileAnotherPlays(void);
extern uint32_t CoopViewFlags(coop_view *view, uint32_t flags, int one_dies_while_another_plays);
extern int CoopHidesFade(int fade, int respawn_on, int one_dies_while_another_plays);

#ifdef __cplusplus
}
#endif

#endif /* _PC_COOP_H_ */
