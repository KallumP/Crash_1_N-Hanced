#ifndef _PC_MADE_MODEL_H_
#define _PC_MADE_MODEL_H_

#include "common.h"
#include "ns.h"
#include "formats/svtx.h"
#include "formats/tgeo.h"

#ifdef __cplusplus
extern "C" {
#endif

/* a model made in code (pc), which a frame finds as it does the game's: by a page table entry */
#define MADE_MODEL_ITEMS 2 /* a header and polygons, as the game's models have */

typedef struct {
  uint32_t entry_words[(sizeof(entry) + MADE_MODEL_ITEMS*sizeof(uint8_t*) + 3) / sizeof(uint32_t)];
  nsd_pte pte;
} made_model;

extern void MadeModelGiveTo(svtx_frame *frame, made_model *model, tgeo_header *header, tgeo_polygon *polygons);

#ifdef __cplusplus
}
#endif

#endif /* _PC_MADE_MODEL_H_ */
