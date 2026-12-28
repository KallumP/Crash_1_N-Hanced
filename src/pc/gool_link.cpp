#include "gool_link.h"

uint32_t GoolLinkRegister(const gool_object *link, uint32_t register_idx) {
  if (!link) { return 0; }
  return link->regs[register_idx];
}
