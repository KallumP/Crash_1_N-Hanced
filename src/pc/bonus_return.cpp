/*
 * crash comes back from a bonus round where the third token was (pc). see bonus_return.h
 */
#include "bonus_return.h"

static int TokenCounterSaves(gool_object *saver) {
  return saver->global->eid == TOKEN_COUNTER_EXEC_EID;
}

vec BonusReturnSpot(gool_object *saver, vec saved_spot, vec token_spot) {
  if (TokenCounterSaves(saver)) { return token_spot; }
  return saved_spot;
}
