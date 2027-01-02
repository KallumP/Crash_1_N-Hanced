#ifndef _PC_TRIAL_CLOCK_MODEL_H_
#define _PC_TRIAL_CLOCK_MODEL_H_

#include "common.h"
#include "formats/svtx.h"
#include "formats/tgeo.h"

/*
 * the time trial clock's model (pc), made here rather than taken from a level's files: a gold stopwatch, with a white
 * face and dark hands on both sides. a frame's vertices are bytes about 128, 4 game units each at a scale of 1
 */
#define TRIAL_CLOCK_MIDDLE       128
#define TRIAL_CLOCK_RADIUS       80
#define TRIAL_CLOCK_FACE_RADIUS  64
#define TRIAL_CLOCK_DEPTH        16  /* from the middle to the front */
#define TRIAL_CLOCK_SEGMENTS     16  /* round the rim */
#define TRIAL_CLOCK_SCALE        0x800

#define TRIAL_CLOCK_VERTICES_MAX 512
#define TRIAL_CLOCK_POLYGONS_MAX 256

typedef enum {
  TRIAL_CLOCK_GOLD,
  TRIAL_CLOCK_WHITE,
  TRIAL_CLOCK_DARK,
  TRIAL_CLOCK_COLOR_COUNT
} trial_clock_color;

#define TRIAL_CLOCK_FRAME_WORDS \
  ((sizeof(svtx_frame) + TRIAL_CLOCK_VERTICES_MAX*sizeof(svtx_vertex) + 3) / sizeof(uint32_t))
#define TRIAL_CLOCK_HEADER_WORDS \
  ((sizeof(tgeo_header) + TRIAL_CLOCK_COLOR_COUNT*sizeof(tgeo_texinfo)) / sizeof(uint32_t))

/* a frame ends in its vertices and a header in its colours, so C++ can't have either as a field */
typedef struct {
  uint32_t frame_words[TRIAL_CLOCK_FRAME_WORDS];
  uint32_t header_words[TRIAL_CLOCK_HEADER_WORDS];
  tgeo_polygon polygons[TRIAL_CLOCK_POLYGONS_MAX];
} trial_clock_model;

static inline svtx_frame *TrialClockFrame(trial_clock_model *model) {
  return reinterpret_cast<svtx_frame*>(model->frame_words);
}

static inline tgeo_header *TrialClockHeader(trial_clock_model *model) {
  return reinterpret_cast<tgeo_header*>(model->header_words);
}

extern void TrialClockMakeModel(trial_clock_model *model);

#endif /* _PC_TRIAL_CLOCK_MODEL_H_ */
