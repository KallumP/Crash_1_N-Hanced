#include "dark_masks_game.h"
#include "dark_masks.h"
#include "death_proof_gems_game.h"
#include "globals.h"
#include "gool.h"
#include "gool_children.h"

extern ns_struct ns;
extern gool_object *crash;

#define AKU_AKU_COUNT_MEMORY 11
#define PICKUP_EXEC          3
#define PICKUP_SUBTYPE       12
#define AKU_AKU_PICKUP       0x6600 /* the pickup's first argument from an aku aku crate */

static uint32_t saved_count;

void DarkMasksSave(void) {
  gool_object *aku_aku;

  saved_count = 0;
  /* not doctor: at a level's start that can still be the last level's aku aku, long freed */
  aku_aku = GoolChildRunning(crash, GOOL_AKU_AKU_EXEC_EID);
  if (aku_aku)
    saved_count = aku_aku->memory[AKU_AKU_COUNT_MEMORY];
}

static void SpawnAkuAkuPickupOnCrash(void) {
  uint32_t args[2] = { AKU_AKU_PICKUP, 0 };
  gool_object *pickup;

  pickup = GoolObjectCreate(crash, PICKUP_EXEC, PICKUP_SUBTYPE, 2, args, 0);
  if (!ISERRORCODE(pickup))
    pickup->creator = crash;
}

void DarkMasksGiveBack(void) {
  if (DarkMasksGivesMaskBack(DeathProofGemsOn(), ns.ldat->lid, saved_count))
    SpawnAkuAkuPickupOnCrash();
}
