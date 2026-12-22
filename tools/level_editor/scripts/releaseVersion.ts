// a release's version, as the release script and the launcher's download take it

const RELEASE_VERSION = /^\d+\.\d+$/;

// two numbers, like 1.5: a release's tag has a v before it, its version doesn't
export const isReleaseVersion = (version: string) => RELEASE_VERSION.test(version);

// what a dev build, which has no release version, goes by; src/pc/release_version.h has it too
export const DEV_BUILD_VERSION = "dev";
