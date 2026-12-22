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
    return JSON.parse(readFileSync(path, "utf8")).version;
  } catch {
    return undefined;
  }
}

// a dev build has no number of its own, so saving on one says less than the release already there
function keepsReleaseVersion(path: string, version: string): boolean {
  const current = readLevelVersion(path);
  return version === DEV_BUILD_VERSION && current !== undefined && isReleaseVersion(current);
}

const isReleaseOrDev = (version: string) => version === DEV_BUILD_VERSION || isReleaseVersion(version);

// what an upload sends: the server only takes a release or dev
export function uploadableLevelVersion(root: string, name: string): string | null {
  const version = readLevelVersion(join(levelFolder(root, name), LEVEL_VERSION_FILE));
  if (version !== undefined && isReleaseOrDev(version)) {
    return version;
  }
  return null;
}

export function writeLevelVersion(root: string, name: string, version: string): void {
  const path = join(levelFolder(root, name), LEVEL_VERSION_FILE);
  if (keepsReleaseVersion(path, version)) {
    return;
  }
  writeFileSync(path, `${JSON.stringify({ version })}\n`);
}
