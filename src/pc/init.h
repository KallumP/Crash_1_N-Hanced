#ifndef _PC_INIT_H_
#define _PC_INIT_H_

#include "ns.h"

#ifdef __cplusplus
extern "C" {
#endif

extern lid_t boot_lid;

extern int init();
extern int _kill();

#ifdef __cplusplus
}
#endif

#endif /* _PC_INIT_H_ */
