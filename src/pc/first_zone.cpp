#include "first_zone.h"

int FirstZoneLasts(int is_first_zone, const entry *from, const entry *to) {
  return is_first_zone && from == to;
}
