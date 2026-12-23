#ifndef _PC_DARK_OBJECT_LIGHT_H_
#define _PC_DARK_OBJECT_LIGHT_H_

#include "geom.h"

#ifdef __cplusplus
extern "C" {
#endif

/* in the dark levels an object is lit only by the light Crash carries: the light's vector on it,
   stronger the nearer it is; dark_dist is how far the light reaches, smaller for a brighter light */
extern vec DarkObjectLight(vec object, vec light_holder, int32_t dark_dist);

#ifdef __cplusplus
}
#endif

#endif /* _PC_DARK_OBJECT_LIGHT_H_ */
