// the note in a downloaded level's folder of the mod.io level and file it's from
import { readFileSync, rmSync, writeFileSync } from "node:fs";
import { join } from "node:path";

const MODIO_NOTE = ".modio.json";

export interface ModioNote {
  modId: number;
  fileId: number;
}

// a note from before downloads kept their file has none
export type SavedModioNote = Omit<ModioNote, "fileId"> & { fileId: number | null };

const isRecord = (value: unknown): value is Record<string, unknown> =>
  typeof value === "object" && value !== null;

// the note's json, or null if there's no note or it can't be read
function parsedNote(folder: string): Record<string, unknown> | null {
  try {
    const note: unknown = JSON.parse(readFileSync(join(folder, MODIO_NOTE), "utf8"));
    if (!isRecord(note)) {
      return null;
    }
    return note;
  } catch {
    return null;
  }
}

function numberOrNull(value: unknown): number | null {
  if (typeof value !== "number") {
    return null;
  }
  return value;
}

// null if folder wasn't downloaded from mod.io, or its note can't be read
export function readModioNote(folder: string): SavedModioNote | null {
  const note = parsedNote(folder);
  const modId = numberOrNull(note?.modId);
  if (modId === null) {
    return null;
  }
  return { modId, fileId: numberOrNull(note?.fileId) };
}

export function writeModioNote(folder: string, note: ModioNote): void {
  writeFileSync(join(folder, MODIO_NOTE), JSON.stringify(note));
}

export function removeModioNote(folder: string): void {
  rmSync(join(folder, MODIO_NOTE), { force: true });
}
