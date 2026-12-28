#ifndef _PC_GFX_RIPPLE_H_
#define _PC_GFX_RIPPLE_H_

#include "formats/zdat.h"

/* a zone has one effect, and these come before the ripple (GfxTransformCurZoneWorlds) */
#define RIPPLE_GIVES_WAY_TO (ZONE_FLAG_DARK2 | ZONE_FLAG_FOG)

static inline int RippleIsZonesEffect(uint32_t zone_flags) {
  return 0;
}

#endif /* _PC_GFX_RIPPLE_H_ */
