/*
 * crash comes back from a bonus round where the third token was (pc). see bonus_return.h
 */
#include "bonus_return.h"

int TokenCounterSaves(gool_object *saver) {
  return saver->global->eid == TOKEN_COUNTER_EXEC_EID;
}
