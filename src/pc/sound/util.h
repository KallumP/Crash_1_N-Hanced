#ifndef _UTIL_H_
#define _UTIL_H_

#include "common.h"

#ifdef __cplusplus
extern "C" {
#endif

extern size_t ADPCMToPCM16(uint8_t *adpcm, size_t size, uint8_t *pcm, int *loop);

extern int16_t VabVolumeToAttenuation(uint8_t tone_vol, uint8_t prog_vol);
extern int16_t FluidSynthAttenuation(int16_t centibels);
extern int16_t VabShiftToFineTune(uint8_t shift);
extern int16_t VabReleaseToTimecents(uint8_t rate, int exponential);
extern size_t VabToSf2(uint8_t *vab, uint8_t *sf2);
extern size_t SeqToMid(uint8_t *seq, uint8_t *mid, size_t *seq_size);

#ifdef __cplusplus
}
#endif

#endif /* _UTIL_H_ */
