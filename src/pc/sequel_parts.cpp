/*
 * the crash 2 and 3 models not drawn as they're stored. see sequel_parts.h
 */
#include "sequel_parts.h"

const sequel_change *SequelChange(eid_t model) { return 0; }
int SequelKeepPart(sequel_triangle *tris, int count, int vertex) { return count; }
void SequelLitColour(const uint8_t facing[3], const uint8_t light[3], uint8_t colour[3]) { }
