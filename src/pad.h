#ifndef _PAD_H_
#define _PAD_H_

#include "common.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
  uint32_t tapped;
  uint32_t held;
  uint32_t held_prev;
  uint32_t tapped_prev;
  uint32_t held_prev2;
} pad;

extern void PadInit(int count);
extern void PadUpdate();

#ifdef __cplusplus
}
#endif

#endif /* _PAD_H_ */
