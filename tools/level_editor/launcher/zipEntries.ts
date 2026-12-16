// reading a zip's files, for an online level and a release from GitHub
import { unzipSync, type Unzipped } from "fflate";

const MAC_FOLDER = "__MACOSX/"; // what a mac adds to a zip it makes
// a file name that stays in its folder on any system: no slashes either way, or a
// drive's colon
const PLAIN_NAME = /^[^\\/:*?"<>|]+$/;

export function tryUnzip(zip: Uint8Array): Unzipped | null {
  try {
    return unzipSync(zip);
  } catch {
    return null;
  }
}

// how big the zip's files are once unzipped, as it says, without unzipping them;
// null if it isn't a zip
export function unzippedSize(zip: Uint8Array): number | null {
  let size = 0;
  try {
    unzipSync(zip, { filter: (file) => { size += file.originalSize; return false; } });
    return size;
  } catch {
    return null;
  }
}

// a zip's file: its path split at each /, and what's in it
export type ZippedFile = [string[], Uint8Array];

// the zip's files, without folders or a mac's extras
export function zippedFiles(unzipped: Unzipped): ZippedFile[] {
  return Object.entries(unzipped)
    .filter(([path]) => !path.endsWith("/") && !path.startsWith(MAC_FOLDER))
    .map(([path, data]) => [path.split("/"), data]);
}

// whether name, one part of a path, stays where it's put: not . or .., and plain
export const isPlainName = (name: string) =>
  PLAIN_NAME.test(name) && name !== "." && name !== "..";
