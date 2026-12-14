#ifndef _PC_MIX_H_
#define _PC_MIX_H_

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* the summed voices are divided by this before output; it keeps the music
   voice (gain 8) and sound effect voices (gain 1) in the same balance as
   the old divide-by-24 mix, only 8x louder */
#define MIX_HEADROOM 3

extern int16_t SwMixToSample(int32_t mixed);
extern int16_t SwMixToSampleOrSilence(int32_t mixed, int muted);

#ifdef __cplusplus
}
#endif

#endif /* _PC_MIX_H_ */
