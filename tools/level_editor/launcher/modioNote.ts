// the .modio.json note in a downloaded level's folder

export interface ModioNote {
  modId: number;
  fileId: number;
}

export interface ReadNote {
  modId: number;
  fileId: number | null;
}

export function readModioNote(_folder: string): ReadNote | null {
  return null;
}

export function writeModioNote(_folder: string, _note: ModioNote): void {}
