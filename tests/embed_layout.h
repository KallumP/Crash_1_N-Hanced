#ifndef _TEST_EMBED_LAYOUT_H_
#define _TEST_EMBED_LAYOUT_H_

#include <stddef.h>
#include "geom.h"
#include "gool.h"
#include "level.h"
#include "title.h"
#include "formats/zdat.h"
#include "pc/gfx/pcgfx.h"

/* the size, then field offsets, of each struct with an EMBEDded one */
#define TEXINFO_LAYOUT { sizeof(texinfo), offsetof(texinfo, rgb), offsetof(texinfo, tpage) }
#define TEXINFO2_LAYOUT { sizeof(texinfo2), offsetof(texinfo2, rgb), offsetof(texinfo2, rgninfos) }
#define GOOL_BOUND_LAYOUT { sizeof(gool_bound), offsetof(gool_bound, p1), offsetof(gool_bound, p2), \
  offsetof(gool_bound, obj) }
#define ZONE_QUERY_LAYOUT { sizeof(zone_query), offsetof(zone_query, ceil), \
  offsetof(zone_query, summary_results), offsetof(zone_query, i) }
#define GOOL_OBJECT_LAYOUT { sizeof(gool_object), offsetof(gool_object, bounds), \
  offsetof(gool_object, colors), offsetof(gool_object, process), offsetof(gool_object, self), \
  offsetof(gool_object, trans), offsetof(gool_object, status_a), offsetof(gool_object, memory) }
#define ZONE_HEADER_LAYOUT { sizeof(zone_header), offsetof(zone_header, display_flags), \
  offsetof(zone_header, vram_fill_height), offsetof(zone_header, gfx), \
  offsetof(zone_header, player_colors) }
#define TITLE_STRUCT_LAYOUT { sizeof(title_struct), offsetof(title_struct, uvinfos), \
  offsetof(title_struct, info), offsetof(title_struct, clut_ids), offsetof(title_struct, unk18) }
#define POLY3I_LAYOUT { sizeof(poly3i), offsetof(poly3i, next), offsetof(poly3i, verts), \
  offsetof(poly3i, flags) }
#define POLY4I_LAYOUT { sizeof(poly4i), offsetof(poly4i, next), offsetof(poly4i, verts), \
  offsetof(poly4i, texid) }

#ifdef __cplusplus
extern "C" {
#endif

extern const size_t c_texinfo_layout[3];
extern const size_t c_texinfo2_layout[3];
extern const size_t c_gool_bound_layout[4];
extern const size_t c_zone_query_layout[4];
extern const size_t c_gool_object_layout[8];
extern const size_t c_zone_header_layout[5];
extern const size_t c_title_struct_layout[5];
extern const size_t c_poly3i_layout[4];
extern const size_t c_poly4i_layout[4];

#ifdef __cplusplus
}
#endif

#endif /* _TEST_EMBED_LAYOUT_H_ */
