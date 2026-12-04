// c1x_tools check-level-updates: the levels downloaded from mod.io whose file
// there has changed since, one line each for the launcher's Levels tab to read
import { existsSync, readdirSync } from "node:fs";
import { join } from "node:path";
import { isProblem, type Answer } from "../scripts/answer";
import { listOnlineLevelsById, type OnlineLevel } from "../scripts/modio";
import { readModioNote, type ModioNote } from "./modioNote";

// what's said before each level's line, which the launcher looks for.
// level_updates.c has the same text, and a test checks the two are the same
export const LEVEL_UPDATE_PREFIX = "level update: ";

interface DownloadedLevel extends ModioNote {
  folder: string;
}

// the levels in level_src/ (root) whose note says the mod.io level and file
// they're from (one downloaded before notes kept its file can't be compared)
function downloadedLevels(root: string): DownloadedLevel[] {
  if (!existsSync(root)) {
    return [];
  }
  const folders = readdirSync(root, { withFileTypes: true }).filter((entry) => entry.isDirectory());
  return folders.flatMap(({ name }) => {
    const note = readModioNote(join(root, name));
    if (note?.fileId == null) {
      return [];
    }
    return [{ folder: name, modId: note.modId, fileId: note.fileId }];
  });
}

const updateLine = ({ folder, modId }: DownloadedLevel) =>
  `${LEVEL_UPDATE_PREFIX}${folder}\t${modId}`;

// says the line of each level in level_src/ (root) with a newer file on mod.io,
// or why it can't tell; returns the exit code, 1 when it can't tell. list is a
// test's stand-in
export async function checkLevelUpdatesCommand(
  root: string,
  say: (line: string) => void,
  list: (ids: number[]) => Promise<Answer<OnlineLevel[]>> = listOnlineLevelsById,
): Promise<number> {
  const downloaded = downloadedLevels(root);
  if (downloaded.length === 0) {
    return 0;
  }
  const online = await list(downloaded.map(({ modId }) => modId));
  if (isProblem(online)) {
    say(`couldn't check the downloaded levels for updates: ${online.problem}`);
    return 1;
  }
  const fileIds = new Map(online.map(({ id, fileId }) => [id, fileId]));
  downloaded
    .filter(({ modId, fileId }) => fileIds.has(modId) && fileIds.get(modId) !== fileId)
    .forEach((level) => say(updateLine(level)));
  return 0;
}
