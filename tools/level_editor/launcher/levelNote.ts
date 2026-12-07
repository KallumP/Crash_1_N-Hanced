export interface LevelNote {
  levelId: number;
  version: number;
}

export const readLevelNote = (_folder: string): LevelNote | null => ({ levelId: 0, version: 0 });
export const writeLevelNote = (_folder: string, _note: LevelNote): void => {};
export const removeLevelNote = (_folder: string): void => {};
