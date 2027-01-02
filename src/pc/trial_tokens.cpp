#include "trial_tokens.h"
#include "gool.h"

uint32_t TrialTokensBoxDrop(int trial_running, uint32_t drop) {
  if (!trial_running) { return drop; }
  switch (drop) {
  case BOX_DROPS_BRIO_TOKEN:
  case BOX_DROPS_CORTEX_TOKEN:
  case BOX_DROPS_TAWNA_TOKEN:
    return BOX_DROPS_USUAL;
  default:
    return drop;
  }
}

int TrialTokensHide(int trial_running, int type, int subtype) {
  if (!trial_running || type != GOOL_PICKUP_TYPE) { return 0; }
  return subtype == BRIO_TOKEN_SUBTYPE || subtype == CORTEX_TOKEN_SUBTYPE || subtype == TAWNA_TOKEN_SUBTYPE;
}
