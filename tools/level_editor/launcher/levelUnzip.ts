// a level downloaded from the level server, unzipped into level_src/: the zip
// holds the level's folder (doc/custom_levels.md), which keeps a note of the
// online level and version it's from
import { existsSync, mkdirSync, renameSync, rmSync, writeFileSync } from "node:fs";
import { join } from "node:path";
import { isBootableName } from "../server/settings";
import type { Answer } from "../scripts/answer";
import { errorMessage } from "../src/errorMessage";
import { isShareableFile } from "../scripts/shareableFile";
import {
  isPlainName,
  tryUnzip,
  unzippedSize,
  zippedFiles,
  type ZippedFile,
} from "./zipEntries";
import { foldersOfLevel, readLevelNote, writeLevelNote, type LevelNote } from "./levelNote";

const allInFolder = (files: ZippedFile[], folder: string): boolean =>
  files.every(([parts]) => parts[0] === folder);

// the shareable files right inside the level's folder, by name; deeper folders are skipped
function levelFiles(files: ZippedFile[]): Map<string, Uint8Array> {
  const direct = files.filter(
    ([parts]) => parts.length === 2 && isPlainName(parts[1]) && isShareableFile(parts[1]),
  );
  return new Map(direct.map(([parts, data]) => [parts[1], data]));
}

function folderNameProblem(name: string): string | null {
  if (!isBootableName(name)) {
    return `The level's folder, ${name}, can only have letters, digits, _ and - in its name.`;
  }
  return null;
}

function missingMapProblem(name: string, files: Map<string, Uint8Array>): string | null {
  if (![...files.keys()].some((file) => file.toLowerCase().endsWith(".obj"))) {
    return `${name} has no map (a .obj) in it.`;
  }
  return null;
}

// a level of the player's own, or another online level's, already in level_src/<name>
function existingFolderProblem(root: string, name: string, levelId: number, isOwn: boolean): string | null {
  const folder = join(root, name);
  if (!existsSync(folder)) {
    return null;
  }
  const note = readLevelNote(folder);
  if (note?.levelId === levelId) {
    return null;
  }
  if (isOwn && !note) {
    return `You have this level already: it's in the "View local levels" tab.`;
  }
  return `There's already a level called ${name} in the "View local levels" tab. `
    + "If it's this one, you have it already; if not, rename its folder in level_src first.";
}

// why the level can't be unzipped into level_src/<name>, or null if it can
function unzipProblem(
  root: string,
  name: string,
  files: Map<string, Uint8Array>,
  levelId: number,
  isOwn: boolean,
): string | null {
  return folderNameProblem(name)
    ?? missingMapProblem(name, files)
    ?? existingFolderProblem(root, name, levelId, isOwn);
}

function writeFiles(folder: string, files: Map<string, Uint8Array>, note: LevelNote | null): void {
  mkdirSync(folder, { recursive: true });
  for (const [file, data] of files) {
    writeFileSync(join(folder, file), data);
  }
  if (note) {
    writeLevelNote(folder, note);
  }
}

// written beside the level's folder first, so one that fails to write leaves the
// version already there; why it couldn't be written, or null
function writeLevel(
  root: string,
  name: string,
  files: Map<string, Uint8Array>,
  note: LevelNote | null,
): string | null {
  const writing = join(root, `.${name}.downloading`);
  rmSync(writing, { recursive: true, force: true });
  try {
    writeFiles(writing, files, note);
  } catch (error) {
    rmSync(writing, { recursive: true, force: true });
    return `The level couldn't be written (${errorMessage(error)}).`;
  }
  const folder = join(root, name);
  rmSync(folder, { recursive: true, force: true });
  renameSync(writing, folder);
  return null;
}

// a copy renamed by the player, or under the folder name the maker used before
function removeOtherCopies(root: string, name: string, levelId: number): void {
  for (const other of foldersOfLevel(root, levelId)) {
    if (other !== name) {
      rmSync(join(root, other), { recursive: true, force: true });
    }
  }
}

// the most a level may be once unzipped, which an upload checks too: its map is text
// that zips about 9 times smaller, so the 50 MB zip limit alone would let more through
export const LEVEL_UNZIPPED_MAX = 200 * 1024 * 1024;

export interface UnzipOptions {
  isOwn?: boolean; // the signed-in player uploaded it
  unzippedMax?: number;
}

// unzips zip, which must hold only the online level's folder, into level_src/
// (root) with note in it, unless it's the player's own, replacing any folder
// downloaded from the same online level
export function unzipLevel(
  root: string,
  folder: string,
  zip: Uint8Array,
  note: LevelNote,
  { isOwn = false, unzippedMax = LEVEL_UNZIPPED_MAX }: UnzipOptions = {},
): Answer<object> {
  if ((unzippedSize(zip) ?? 0) > unzippedMax) {
    return { problem: "The level is too big once unzipped." };
  }
  const unzippedFiles = tryUnzip(zip);
  if (!unzippedFiles) {
    return { problem: "The download isn't a zip." };
  }
  const entries = zippedFiles(unzippedFiles);
  if (!allInFolder(entries, folder)) {
    return { problem: `The zip must hold only the level's folder, ${folder}.` };
  }
  const files = levelFiles(entries);
  const problem = unzipProblem(root, folder, files, note.levelId, isOwn);
  if (problem) {
    return { problem };
  }
  const notWritten = writeLevel(root, folder, files, isOwn ? null : note);
  if (notWritten) {
    return { problem: notWritten };
  }
  removeOtherCopies(root, folder, note.levelId);
  return {};
}
