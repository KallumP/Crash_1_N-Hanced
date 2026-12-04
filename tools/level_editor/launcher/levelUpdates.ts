// c1x_tools check-level-updates: the levels downloaded from mod.io whose file
// there has changed since, one line each for the launcher's Levels tab to read
import type { Answer } from "../scripts/answer";
import { listOnlineLevelsById, type OnlineLevel } from "../scripts/modio";

export const LEVEL_UPDATE_PREFIX = "level update: ";

export async function checkLevelUpdatesCommand(
  _root: string,
  _say: (line: string) => void,
  _list: (ids: number[]) => Promise<Answer<OnlineLevel[]>> = listOnlineLevelsById,
): Promise<number> {
  return 0;
}
