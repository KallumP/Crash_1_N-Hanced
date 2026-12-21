#include "dark_masks_game.h"
#include "dark_masks.h"
#include "death_proof_gems_game.h"
#include "gemless_saving.h"
#include "globals.h"
#include "gool.h"
#include "pc/settings.h"

extern ns_struct ns;
extern gool_object *crash;

#define AKU_AKU_COUNT_MEMORY 11
#define PICKUP_EXEC          3
#define PICKUP_SUBTYPE       12
#define AKU_AKU_PICKUP       0x6600 /* the pickup's first argument from an aku aku crate */

static uint32_t saved_count;

static int DarkMasksOn(void) {
  if (DeathProofGemsOn()) { return 1; }
  return IsGemlessSavingOn(game_settings.memory_card, game_settings.gemless_saving, pbak_state,
    ns.ldat->lid);
}

/* not doctor: at a level's start that can still be the last level's aku aku, long freed */
static gool_object *AkuAkuOf(gool_object *player) {
  gool_object *child;

  for (child=player->children;child;child=child->sibling) {
    if (child->global && child->global->eid == GOOL_AKU_AKU_EXEC_EID) { return child; }
  }
  return 0;
}

void DarkMasksSave(void) {
  gool_object *aku_aku;

  saved_count = 0;
  aku_aku = AkuAkuOf(crash);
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
  int masks, i;

  masks = DarkMasksToGiveBack(DarkMasksOn(), ns.ldat->lid, saved_count);
  for (i=0;i<masks;i++)
    SpawnAkuAkuPickupOnCrash();
}
