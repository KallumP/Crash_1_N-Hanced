#include "gool_link.h"

uint32_t GoolLinkRegister(const gool_object *link, uint32_t register_idx) {
  if (!link) { return 0; }
  return link->regs[register_idx];
}

void GoolLinkSetRegister(gool_object *link, uint32_t register_idx, uint32_t value) {
  if (!link) { return; }
  link->regs[register_idx] = value;
}

uint32_t GoolLinkColor(const gool_object *link, uint32_t color_idx) {
  if (!link) { return 0; }
  return link->colors_i[color_idx];
}

void GoolLinkSetColor(gool_object *link, uint32_t color_idx, uint32_t value) {
  if (!link) { return; }
  link->colors_i[color_idx] = value;
}
