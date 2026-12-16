#ifndef _LAUNCHER_TOOL_OUTPUT_H_
#define _LAUNCHER_TOOL_OUTPUT_H_

/*
 * reading what c1x's tools say (tools.h): its lines, and the numbers and the
 * tab-separated fields in them
 */
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* how many digits text starts with */
extern size_t DigitCount(const char *text);

/* the most digits an id has: more could be too big for an int */
#define ID_DIGITS_MAX 9

/* the id text starts with, and its digit count in *digits; 0 if it doesn't
   start with one, or it has more than ID_DIGITS_MAX digits */
extern int ReadId(const char *text, size_t *digits);

/* the id at the start of line, then the tab after it, with their length in
   *length; 0 if there isn't one */
extern int ReadIdAndTab(const char *line, size_t *length);

/* the field after field (length long), past the tab between them; 0 if there's no tab */
extern const char *FieldAfter(const char *field, size_t length);

/* how many characters text has before its line ends, or it does */
extern size_t LineLength(const char *text);

/* what's after prefix in output, to its line's end (length long); 0 if prefix
   isn't there, or its line hasn't ended yet (the output is read while the tools
   run, so more of it may be to come) */
extern const char *CompleteLineAfter(const char *output, const char *prefix,
  size_t *length);

/* how many characters text has before a tab, or its line's end */
extern size_t FieldLength(const char *text);

/* the first length characters of text into to (size long), cut short to fit */
extern void CopyCutShort(char *to, size_t size, const char *text, size_t length);

/* the first length characters of text into to (size long), or "" if they don't
   all fit; whether they did */
extern int CopyWhole(char *to, size_t size, const char *text, size_t length);

#ifdef __cplusplus
}
#endif

#endif /* _LAUNCHER_TOOL_OUTPUT_H_ */
