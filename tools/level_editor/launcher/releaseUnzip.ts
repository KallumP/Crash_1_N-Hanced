// a release of c1x, unzipped beside the folder the player has now: its zip holds
// one folder, whatever its name
import { existsSync, mkdirSync, writeFileSync } from "node:fs";
import { dirname, join } from "node:path";
import type { Answer } from "../scripts/answer";
import { isPlainName, tryUnzip, zippedFiles } from "./zipEntries";

const isSafelyInside = (top: string, parts: string[]) =>
  parts.length > 1 && parts[0] === top && parts.every(isPlainName);
const areAllSafelyInside = (top: string, files: [string[], Uint8Array][]) =>
  files.every(([parts]) => isSafelyInside(top, parts));
const topFolderOf = ([parts]: [string[], Uint8Array]) => parts[0];

// undefined when a file is outside it, or has a name that could leave it
function sharedTopFolder(files: [string[], Uint8Array][]): string | undefined {
  if (files.length === 0) {
    return undefined;
  }
  const top = topFolderOf(files[0]);
  if (!areAllSafelyInside(top, files)) {
    return undefined;
  }
  return top;
}

function writeFiles(parent: string, files: [string[], Uint8Array][]): void {
  for (const [parts, data] of files) {
    const path = join(parent, ...parts);
    mkdirSync(dirname(path), { recursive: true });
    writeFileSync(path, data);
  }
}

// unzips version's zip into parent as the folder it holds, leaving one already
// there alone; the new folder's path
export function unzipRelease(
  parent: string,
  zip: Uint8Array,
  version: string,
): Answer<{ folder: string }> {
  const unzipped = tryUnzip(zip);
  if (!unzipped) {
    return { problem: "The download isn't a zip." };
  }
  const files = zippedFiles(unzipped);
  const top = sharedTopFolder(files);
  if (top === undefined) {
    return { problem: `The download isn't c1x ${version}.` };
  }
  const folder = join(parent, top);
  if (existsSync(folder)) {
    return { problem: `${folder} is already there: delete or rename it first.` };
  }
  writeFiles(parent, files);
  return { folder };
}
