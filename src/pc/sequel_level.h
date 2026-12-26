#ifndef _PC_SEQUEL_LEVEL_H_
#define _PC_SEQUEL_LEVEL_H_

#include "common.h"
#include "ns.h"

/*
 * a crash 2 or 3 level's file (its .nsf), from the player's own disc: a run of chunks, each a page as crash 1's are
 * (entries, or a texture page), some compressed. its pages, decompressed, are searched as a crash 1 level's are
 * (BorrowFindEntry)
 */
/*
 * an animation's frame group, in its object's code (an entry of type 11): how many frames it shows, whether every
 * other one is halfway between two of its own, and (crash 3's only) the model it moves
 */
#define SEQUEL_OBJECT_TYPE       11
#define SEQUEL_FRAME_GROUPS_ITEM 5

typedef struct {
  eid_t anim;
  eid_t model;
  int frame_count;
  int interpolated;
} sequel_frame_group;

extern uint8_t *SequelLevelPages(const uint8_t *nsf, size_t size, size_t *pages_size);
extern int SequelFrameGroup(uint8_t *pages, size_t size, int game, eid_t anim, sequel_frame_group *group);

/* every group in its level's code, up to most, crash 2's naming no model (its animation's first frame does); how many */
extern int SequelFrameGroups(uint8_t *pages, size_t size, int game, sequel_frame_group *groups, int most);

#endif /* _PC_SEQUEL_LEVEL_H_ */
