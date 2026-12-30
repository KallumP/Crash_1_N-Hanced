#ifndef _PC_SEQUEL_CONVERT_H_
#define _PC_SEQUEL_CONVERT_H_

#include "common.h"
#include "geom.h"
#include "sequel_model.h"

/*
 * a crash 2 or 3 model in crash 1's formats. a level converted holds, a page each (or as many as it needs), the
 * chosen animation's model as crash 1's (a vertex for each colour a vertex has), every animation of that model as a
 * coloured one (its in-between frames made), and the model's texture pages. the model and its pages are renamed for
 * their game, so that none is taken for another game's of the same name
 */
extern int SequelTexinfo(const sequel_model *model, const sequel_triangle *tri, texinfo *info);
extern eid_t SequelModelName(eid_t model, int game);
extern eid_t SequelPageName(eid_t page, int game);
extern uint8_t *SequelConvertLevel(uint8_t *pages, size_t size, int game, eid_t anim, size_t *converted_size);
extern uint8_t *SequelReadConverted(const char *nsf_path, int game, eid_t anim, size_t *converted_size);

#endif /* _PC_SEQUEL_CONVERT_H_ */
