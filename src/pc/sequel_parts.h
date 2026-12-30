#ifndef _PC_SEQUEL_PARTS_H_
#define _PC_SEQUEL_PARTS_H_

#include "sequel_model.h"

/*
 * the crash 2 and 3 models not drawn as they're stored: polar's only running animations are of him and crash riding
 * him, one model, and a crystal's colours are the way its faces point, which its game lights as it draws it. and
 * crash's spin is a model of its own
 */
#define SEQUEL_WHOLE -1

typedef struct {
  const char *model;
  int part;         /* a vertex of the one part of it that's drawn, or SEQUEL_WHOLE */
  uint8_t light[3]; /* what colour its faces are lit; 0s if its colours are its own */
} sequel_change;

extern const sequel_change *SequelChange(eid_t model);
extern int SequelCentredFrame(eid_t anim);
extern eid_t SequelSpinModel(eid_t model);
extern int SequelKeepPart(sequel_triangle *tris, int count, int vertex);
extern void SequelLitColour(const uint8_t facing[3], const uint8_t light[3], uint8_t colour[3]);

#endif /* _PC_SEQUEL_PARTS_H_ */
