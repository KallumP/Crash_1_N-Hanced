/*
 * the version of the release the game and launcher were built for (see
 * doc/releasing.md). make builds this file again when C1X_VERSION isn't what
 * it was built with
 */
#include "release_version.h"

#ifndef C1X_VERSION
#define C1X_VERSION ""
#endif

const char *ReleaseVersion() {
  return C1X_VERSION;
}
