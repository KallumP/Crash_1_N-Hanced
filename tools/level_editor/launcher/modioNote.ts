// the note in a downloaded level's folder of the mod.io level and file it's from
import { existsSync, readFileSync, rmSync, writeFileSync } from "node:fs";
import { join } from "node:path";

const MODIO_NOTE = ".modio.json";

export interface ModioNote {
  modId: number;
  fileId: number;
}

// a note from before downloads kept their file has none
export interface ReadNote {
  modId: number;
  fileId: number | null;
}

function parsedNote(folder: string): unknown {
  try {
    return JSON.parse(readFileSync(join(folder, MODIO_NOTE), "utf8"));
  } catch {
    return null;
  }
}

// null if folder wasn't downloaded from mod.io, or its note can't be read
export function readModioNote(folder: string): ReadNote | null {
  if (!existsSync(join(folder, MODIO_NOTE))) {
    return null;
  }
  const note = parsedNote(folder) as Partial<Record<keyof ModioNote, unknown>> | null;
  if (typeof note?.modId !== "number") {
    return null;
  }
  return { modId: note.modId, fileId: typeof note.fileId === "number" ? note.fileId : null };
}

export function writeModioNote(folder: string, note: ModioNote): void {
  writeFileSync(join(folder, MODIO_NOTE), JSON.stringify(note));
}

export function removeModioNote(folder: string): void {
  rmSync(join(folder, MODIO_NOTE), { force: true });
}
