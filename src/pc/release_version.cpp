/*
 * the version of the release the game and launcher were built for (see
 * doc/releasing.md). make builds this file again when C1X_VERSION isn't what
 * it was built with
 */
#include "release_version.h"

/* make always gives C1X_VERSION (see the Makefile); this is for editors, which don't see it */
#ifndef C1X_VERSION
#define C1X_VERSION ""
#endif

const char *ReleaseVersion(void) {
  return C1X_VERSION;
}
