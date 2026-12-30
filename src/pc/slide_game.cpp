#include <stdio.h>
#include <stdlib.h>
#include <SDL2/SDL.h>
#include "slide_game.h"
#include "slide.h"
#include "audio.h"
#include "borrow.h"
#include "coop.h"
#include "jumpbits.h"
#include "sequel_level.h"
#include "settings.h"
#include "spin.h"
#include "standin.h"
#include "globals.h"

extern uint32_t frames_elapsed;
extern int paused;

#define SLIDE_SOUND        "Sld0A" /* crash 2's */
#define SPIN_SOUND         "spn0A" /* crash 1's */
#define SLIDE_SOUND_PITCH  832  /* the middle of the pitches crash 2 plays it at, a little different each time */
#define SLIDE_SOUND_VOLUME 3685 /* and of its volumes */
#define AUDIO_SET_PITCH    1

typedef struct {
  int tried;
  int is_extracted; /* crash 2's level file is there */
  entry *adio;      /* 0 if it has no slide sound */
  nsd_pte pte;      /* the sound is found by it, as one of the level's own is */
  eid_t ref;
} slide_files;

static crash_slide slides[GOOL_PLAYER_COUNT];
static int jumped_out[GOOL_PLAYER_COUNT]; /* last frame, his jump yet to be raised */
static slide_files files;

static void KeepSound(uint8_t *pages, size_t size) {
  entry *adio = BorrowEntry(pages, size, NSStringToEID(SLIDE_SOUND));

  if (!adio) { return; }
  adio->items[0] = reinterpret_cast<uint8_t*>(adio) + adio->item_offsets[0];
  adio->items[1] = reinterpret_cast<uint8_t*>(adio) + adio->item_offsets[1]; /* where it ends */
  files.adio = adio;
  files.pte.entry_ptr = adio;
  files.pte.eid = adio->eid;
  files.ref = reinterpret_cast<eid_t>(&files.pte);
}

static void ReadFiles(void) {
  player_model crash = {}, crash_2s;
  char nsf_path[64];
  uint8_t *nsf, *pages;
  size_t nsf_size, size;

  files.tried = 1;
  crash_2s = StandInSlideModel(&crash);
  StandInSequelLevelPath(&crash_2s, nsf_path, sizeof(nsf_path));
  nsf = static_cast<uint8_t*>(SDL_LoadFile(nsf_path, &nsf_size));
  if (!nsf) { return; }
  files.is_extracted = 1;
  pages = SequelLevelPages(nsf, nsf_size, &size);
  SDL_free(nsf);
  if (!pages) { return; }
  KeepSound(pages, size);
  free(pages);
}

static int CanSlide(gool_object *player) {
  if (!game_settings.slide || pbak_state || !GoolRunsCrashCode(player)) { return 0; }
  if (!files.tried) { ReadFiles(); }
  return files.is_extracted;
}

static slide_player PlayerNow(gool_object *player) {
  pad controller = CoopPlayerPad(player);
  slide_player now;

  now.state = player->state;
  now.tapped = controller.tapped;
  now.held = controller.held;
  now.on_floor = (player->status_a & CRASH_ON_FLOOR) != 0;
  now.spin_started = player->memory[SPIN_START_MEMORY];
  now.spins_left = SpinsLeft(frames_elapsed, player->memory[SPIN_STAMP_MEMORY]);
  return now;
}

/* straight into the spin itself, past the state that takes a spin's charge */
static void Begin(gool_object *player) {
  if (ISERRORCODE(GoolObjectChangeState(player, CRASH_GROUND_SPIN_STATE, 0, 0))) { return; }
  player->memory[SPIN_START_MEMORY] = frames_elapsed;
  player->speed = SlideKickedSpeed(player->speed);
}

static void RaiseJump(gool_object *player, int idx) {
  if (jumped_out[idx] && player->state == CRASH_JUMP_STATE)
    player->velocity.y += SLIDE_JUMP_EXTRA;
  jumped_out[idx] = 0;
}

static void Take(gool_object *player, int idx, slide_step step) {
  switch (step) {
  case SLIDE_CARRIES_ON: return;
  case SLIDE_BEGINS: Begin(player); return;
  case SLIDE_JUMPS:
    GoolObjectChangeState(player, CRASH_JUMP_STATE, 0, 0);
    jumped_out[idx] = 1; /* his gool code sets the jump's own speed this frame */
    return;
  case SLIDE_SPINS: GoolObjectChangeState(player, CRASH_SPIN_CHARGE_STATE, 0, 0); return;
  case SLIDE_ENDS_RUNNING: GoolObjectChangeState(player, CRASH_RUN_STATE, 0, 0); return;
  case SLIDE_ENDS_FALLING: GoolObjectChangeState(player, CRASH_FALL_STATE, 0, 0); return;
  }
}

void SlidePlayerUpdate(gool_object *player) {
  int idx = CoopPlayerIndex(player);
  slide_player now;

  if (paused) { return; }
  RaiseJump(player, idx);
  if (!CanSlide(player)) {
    slides[idx] = {};
    return;
  }
  now = PlayerNow(player);
  Take(player, idx, SlideStep(&slides[idx], &now));
}

int SlideIsOn(gool_object *obj) {
  return CoopIsPlayer(obj) && slides[CoopPlayerIndex(obj)].phase == SLIDE_ON && obj->state == CRASH_GROUND_SPIN_STATE;
}

int SlideFrame(gool_object *obj) {
  return slides[CoopPlayerIndex(obj)].frames;
}

static int IsInSlideSpin(gool_object *obj) {
  return CoopIsPlayer(obj) && SlideIsSpin(&slides[CoopPlayerIndex(obj)]);
}

int SlideSteers(gool_object *obj) {
  return SlideIsOn(obj) || (IsInSlideSpin(obj) && obj->state == CRASH_GROUND_SPIN_STATE);
}

static slide_hold HoldOf(gool_object *player, int is_held, int32_t way) {
  if (!is_held) { return SLIDE_LET_GO; }
  if (abs(GoolAngDiff(player->target_rot.x, way)) <= SLIDE_STEERED_MOST) { return SLIDE_STEERED; }
  return SLIDE_HELD_BACK;
}

void SlideSteer(gool_object *player, int is_held, int32_t way, int32_t ticks) {
  slide_hold hold = HoldOf(player, is_held, way);

  if (hold == SLIDE_STEERED)
    player->target_rot.x = GoolObjectRotate(player->target_rot.x, way, SLIDE_TURN, 0);
  if (SlideIsOn(player))
    player->speed = SlideSpeed(player->speed, hold == SLIDE_STEERED, ticks);
  else
    player->speed = SlideSpinSpeed(player->speed, hold, ticks);
}

/* leant by his pitch, with rot.z at the way he goes, as a hyper spin leans him (LeanForward) */
void SlideLeanSpin(gool_object *obj) {
  if (!IsInSlideSpin(obj)) { return; }
  obj->rot.z = obj->target_rot.x;
  obj->rot.y += SLIDE_SPIN_TILT;
}

static int IsSpinSound(eid_t *adio) {
  entry *sound = NSLookup(adio);

  return !ISERRORCODE(sound) && sound->eid == NSStringToEID(SPIN_SOUND);
}

int SlidePlaysSound(gool_object *obj, eid_t *adio) {
  generic pitch;

  if (!SlideIsOn(obj) || !files.adio || !IsSpinSound(adio)) { return 0; }
  pitch.s32 = SLIDE_SOUND_PITCH;
  AudioControl(0, AUDIO_SET_PITCH, &pitch, obj);
  obj->voice_id = AudioVoiceCreate(obj, &files.ref, SLIDE_SOUND_VOLUME);
  return 1;
}
