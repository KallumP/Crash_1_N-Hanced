#include <SDL2/SDL.h>
#include "dark_masks_game.h"
#include "dark_masks.h"
#include "death_proof_gems_game.h"
#include "globals.h"
#include "gool.h"
#include "gool_children.h"

extern ns_struct ns;
extern gool_object *crash;

#define AKU_AKU_COUNT_MEMORY   11
#define PICKUP_EXEC            3      /* the pickups' exec slot (FruiC) */
#define AKU_AKU_PICKUP_SUBTYPE 12
#define AKU_AKU_PICKUP_ARG     0x6600 /* what an aku aku crate passes its pickup */
#define FREE_ROOM_IF_FULL      1      /* a full pool ends a disposable object for it */

static uint32_t aku_aku_count_at_checkpoint;

void DarkMasksForget(void) {
  aku_aku_count_at_checkpoint = 0;
}

void DarkMasksNoteCheckpoint(void) {
  gool_object *aku_aku;

  DarkMasksForget();
  /* not doctor: at a level's start that can still be the last level's aku aku, long freed */
  aku_aku = GoolChildRunning(crash, GOOL_AKU_AKU_EXEC_EID);
  if (aku_aku)
    aku_aku_count_at_checkpoint = aku_aku->memory[AKU_AKU_COUNT_MEMORY];
}

static void SpawnAkuAkuPickupOnCrash(void) {
  uint32_t args[] = { AKU_AKU_PICKUP_ARG, 0 };
  gool_object *pickup;

  pickup = GoolObjectCreate(crash, PICKUP_EXEC, AKU_AKU_PICKUP_SUBTYPE, SDL_arraysize(args), args,
    FREE_ROOM_IF_FULL);
  if (!ISERRORCODE(pickup))
    pickup->creator = crash; /* the spawn opcode sets this, GoolObjectCreate leaves it */
}

void DarkMasksGiveBack(void) {
  if (DarkMasksGivesMaskBack(DeathProofGemsOn(), ns.ldat->lid, aku_aku_count_at_checkpoint))
    SpawnAkuAkuPickupOnCrash();
}
