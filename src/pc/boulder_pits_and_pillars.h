#ifndef _PC_BOULDER_PITS_AND_PILLARS_H_
#define _PC_BOULDER_PITS_AND_PILLARS_H_

#include <vector>
#include "ns.h"
#include "geom.h"

/* where the boulder levels' pits and round pillars are */
#define BOULDER_PATH_WIDTH 2400

typedef struct {
  vec middle; /* of its top */
  int32_t radius;
} boulder_pillar;

/* an edge of the path where a pit starts or ends: it runs across the whole path, at one z */
typedef struct {
  int32_t z;
  int32_t left;
  int32_t y; /* about: it's uneven */
} boulder_lip;

typedef struct {
  boulder_lip copied_lip; /* the near one whose wall is copied */
  boulder_lip near_lip;
  boulder_lip far_lip;
} boulder_pit;

extern const std::vector<boulder_pit> &BoulderPits(lid_t lid);
extern const std::vector<boulder_pillar> &BoulderPillars(lid_t lid);

#endif /* _PC_BOULDER_PITS_AND_PILLARS_H_ */
