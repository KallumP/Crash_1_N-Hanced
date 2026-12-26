#include "first_zone.h"

int FirstZoneLasts(int was_first, const entry *from, const entry *to) {
  return was_first && from == to;
}
