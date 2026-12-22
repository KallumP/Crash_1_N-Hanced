/*
 * the version of the release the game and launcher were built for (see
 * doc/releasing.md). make builds this file again when C1X_VERSION isn't what
 * it was built with
 */
#include <cstring>
#include "release_version.h"

/* make always gives C1X_VERSION (see the Makefile); this is for editors, which don't see it */
#ifndef C1X_VERSION
#define C1X_VERSION ""
#endif

const char *ReleaseVersion() {
  return C1X_VERSION;
}

int IsDevBuildVersion(const char *version) {
  return !version[0] || std::strcmp(version, DEV_BUILD_VERSION) == 0;
}
