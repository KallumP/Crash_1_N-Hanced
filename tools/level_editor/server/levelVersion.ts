// the c1x version a level was last saved on in the editor, which the launcher shows.
// it's a file of its own, not a level.cfg setting, as builds before v1.9 refuse a
// level.cfg setting they don't know; they read only the .json files they know by name
import { existsSync, readFileSync, writeFileSync } from "node:fs";
import { join } from "node:path";
import { DEV_BUILD_VERSION, isReleaseVersion } from "../scripts/releaseVersion";
import { levelFolder } from "./levels";

export const LEVEL_VERSION_FILE = "c1x_version.json";

function readLevelVersion(path: string): string | undefined {
  if (!existsSync(path)) {
    return undefined;
  }
  try {
    const version: unknown = JSON.parse(readFileSync(path, "utf8")).version;
    if (typeof version === "string") {
      return version;
    }
    return undefined;
  } catch {
    return undefined;
  }
}

// a dev build has no number of its own, so saving on one says less than the release already there
function keepsReleaseVersion(path: string, version: string): boolean {
  const current = readLevelVersion(path);
  return version === DEV_BUILD_VERSION && current !== undefined && isReleaseVersion(current);
}

// the levels table's cap: the launcher keeps a version in 16 bytes, its end included
const LEVELS_TABLE_VERSION_MAX = 15;

const isReleaseOrDev = (version: string) => version === DEV_BUILD_VERSION || isReleaseVersion(version);

const isTakenByLevelsTable = (version: string) =>
  version.length <= LEVELS_TABLE_VERSION_MAX && isReleaseOrDev(version);

const levelVersionPath = (root: string, name: string) => join(levelFolder(root, name), LEVEL_VERSION_FILE);

export function uploadableLevelVersion(root: string, name: string): string | null {
  const version = readLevelVersion(levelVersionPath(root, name));
  if (version !== undefined && isTakenByLevelsTable(version)) {
    return version;
  }
  return null;
}

export function writeLevelVersion(root: string, name: string, version: string): void {
  const path = levelVersionPath(root, name);
  if (keepsReleaseVersion(path, version)) {
    return;
  }
  writeFileSync(path, `${JSON.stringify({ version })}\n`);
}
