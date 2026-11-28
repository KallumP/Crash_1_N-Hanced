#include "model_list.h"

const model_choice model_list[] = { { "", "Crash", "crash" } };
const int model_list_count = 0;

int ModelListFind(const player_model *model) { return -1; }
const char *ModelListName(const player_model *model, char code[STANDIN_VALUE_MAX]) { return ""; }
