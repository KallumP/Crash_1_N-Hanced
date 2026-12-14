#ifndef _LAUNCHER_DAYS_H_
#define _LAUNCHER_DAYS_H_

#include <stddef.h>

/* a day as YYYY-MM-DD, with its terminating 0 */
#define DAY_TEXT_MAX 11
/* a day as players read it, like 25th Dec, 2026, with its terminating 0 */
#define READABLE_DAY_MAX 16

/* day (YYYY-MM-DD) as players read it, like 5th Dec, 2025, into text (size long);
   a day it can't read is left as it is */
void ReadableDay(const char *day, char *text, size_t size);

#endif /* _LAUNCHER_DAYS_H_ */
