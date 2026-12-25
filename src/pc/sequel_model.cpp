/*
 * a crash 2 or 3 model. see sequel_model.h
 */
#include "sequel_model.h"

int SequelReadModel(const entry *en, size_t room, sequel_model *model) {
  (void)en; (void)room; (void)model;
  return 0;
}

int SequelTriangles(const sequel_model *model, sequel_triangle *tris, int most) {
  (void)model; (void)tris; (void)most;
  return -1;
}
