#ifndef _PC_MATH_H_
#define _PC_MATH_H_

#include "common.h"

#ifdef __cplusplus
extern "C" {
#endif

int16_t msin(uint32_t a);
int16_t mcos(uint32_t a);
int32_t matan2(int32_t y, int32_t x);
int32_t msqrt(int32_t a);

#ifdef __cplusplus
}
#endif

#endif /* _PC_MATH_H_ */


