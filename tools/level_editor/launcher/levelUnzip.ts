// a level downloaded from the level server, unzipped into level_src/: the zip
// holds the level's folder (doc/custom_levels.md), which keeps a note of the
// online level and version it's from
import { existsSync, mkdirSync, renameSync, rmSync, writeFileSync } from "node:fs";
import { join } from "node:path";
import { isBootableName } from "../server/settings";
import type { Answer } from "../scripts/answer";
import { errorMessage } from "../src/errorMessage";
import { isLevelsKindOfFile } from "../scripts/levelFileKind";
import { isPlainName, tryUnzip, unzippedSize, zippedFiles } from "./zipEntries";
import { foldersOfLevel, readLevelNote, writeLevelNote, type LevelNote } from "./levelNote";

// the one folder all the files are in, or null if they aren't in one
function levelFolderName(files: [string[], Uint8Array][]): string | null {
  const folders = new Set(files.map(([parts]) => parts[0]));
  if (folders.size !== 1 || files.some(([parts]) => parts.length < 2)) {
    return null;
  }
  return [...folders][0];
}

// the level's kinds of files right inside its folder, by name; deeper folders are skipped
function levelFiles(files: [string[], Uint8Array][]): Map<string, Uint8Array> {
  const direct = files.filter(
    ([parts]) => parts.length === 2 && isPlainName(parts[1]) && isLevelsKindOfFile(parts[1]),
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
function existingFolderProblem(root: string, name: string, levelId: number): string | null {
  const folder = join(root, name);
  if (existsSync(folder) && readLevelNote(folder)?.levelId !== levelId) {
    return `There's already a level called ${name}: rename its folder in level_src first.`;
  }
  return null;
}

// why the level can't be unzipped into level_src/<name>, or null if it can
function unzipProblem(
  root: string,
  name: string,
  files: Map<string, Uint8Array>,
  levelId: number,
): string | null {
  return folderNameProblem(name)
    ?? missingMapProblem(name, files)
    ?? existingFolderProblem(root, name, levelId);
}

function writeFiles(folder: string, files: Map<string, Uint8Array>, note: LevelNote): void {
  mkdirSync(folder, { recursive: true });
  for (const [file, data] of files) {
    writeFileSync(join(folder, file), data);
  }
  writeLevelNote(folder, note);
}

// written beside the level's folder first, so one that fails to write leaves the
// version already there; why it couldn't be written, or null
function writeLevel(
  root: string,
  name: string,
  files: Map<string, Uint8Array>,
  note: LevelNote,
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

// a level's zip is at most 50 MB, and its files compress little
export const LEVEL_UNZIPPED_MAX = 200 * 1024 * 1024;

// unzips zip into level_src/ (root) with note in its folder, replacing any
// folder downloaded from the same online level; its folder's name
export function unzipLevel(
  root: string,
  zip: Uint8Array,
  note: LevelNote,
  unzippedMax = LEVEL_UNZIPPED_MAX,
): Answer<{ name: string }> {
  if ((unzippedSize(zip) ?? 0) > unzippedMax) {
    return { problem: "The level is too big once unzipped." };
  }
  const unzippedFiles = tryUnzip(zip);
  if (!unzippedFiles) {
    return { problem: "The download isn't a zip." };
  }
  const entries = zippedFiles(unzippedFiles);
  const name = levelFolderName(entries);
  if (name === null) {
    return { problem: "The zip doesn't hold one level's folder." };
  }
  const files = levelFiles(entries);
  const problem = unzipProblem(root, name, files, note.levelId);
  if (problem) {
    return { problem };
  }
  const notWritten = writeLevel(root, name, files, note);
  if (notWritten) {
    return { problem: notWritten };
  }
  removeOtherCopies(root, name, note.levelId);
  return { name };
}
