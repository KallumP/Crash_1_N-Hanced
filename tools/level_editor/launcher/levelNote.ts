// the note in a downloaded level's folder of the online level and version it's from
import { readdirSync, readFileSync, rmSync, writeFileSync } from "node:fs";
import { join } from "node:path";

// levels.cpp reads the same file, and a test checks the two are the same
export const LEVEL_NOTE = ".online_level.json";

export interface LevelNote {
  levelId: number;
  version: number;
}

function isLevelNote(note: unknown): note is LevelNote {
  if (typeof note !== "object" || note === null) {
    return false;
  }
  const { levelId, version } = note as Record<string, unknown>;
  return typeof levelId === "number" && typeof version === "number";
}

// null if folder wasn't downloaded, or its note can't be read
export function readLevelNote(folder: string): LevelNote | null {
  try {
    const note: unknown = JSON.parse(readFileSync(join(folder, LEVEL_NOTE), "utf8"));
    if (!isLevelNote(note)) {
      return null;
    }
    return { levelId: note.levelId, version: note.version };
  } catch {
    return null;
  }
}

export function writeLevelNote(folder: string, note: LevelNote): void {
  writeFileSync(join(folder, LEVEL_NOTE), JSON.stringify(note));
}

export function removeLevelNote(folder: string): void {
  rmSync(join(folder, LEVEL_NOTE), { force: true });
}

// the folders in level_src/ (root) downloaded from the online level levelId
export function foldersOfLevel(root: string, levelId: number): string[] {
  return readdirSync(root).filter((folder) => readLevelNote(join(root, folder))?.levelId === levelId);
}
