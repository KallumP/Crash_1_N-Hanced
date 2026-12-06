// c1x_tools check-level-updates: the levels downloaded from mod.io with a newer
// file there, one line each for the launcher's Levels tab to read. mod.io only
// changes a mod's file when a newer one is uploaded, so a different file is newer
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

// a level whose note says no file can't be compared, so is left out
function downloadedLevels(root: string): DownloadedLevel[] {
  if (!existsSync(root)) {
    return [];
  }
  return readdirSync(root).flatMap((name) => {
    const note = readModioNote(join(root, name));
    if (note?.fileId == null) {
      return [];
    }
    return [{ folder: name, modId: note.modId, fileId: note.fileId }];
  });
}

const updateLine = ({ folder, modId }: DownloadedLevel) =>
  `${LEVEL_UPDATE_PREFIX}${folder}\t${modId}`;

// a level taken off mod.io has none
function hasNewerFile(
  level: DownloadedLevel,
  onlineFileIds: Map<number, number>,
): boolean {
  const onlineFileId = onlineFileIds.get(level.modId);
  return onlineFileId !== undefined && onlineFileId !== level.fileId;
}

function levelsWithNewerFile(
  downloaded: DownloadedLevel[],
  online: OnlineLevel[],
): DownloadedLevel[] {
  const onlineFileIds = new Map(online.map(({ id, fileId }) => [id, fileId]));
  return downloaded.filter((level) => hasNewerFile(level, onlineFileIds));
}

// says each level in level_src/ (root) with a newer file on mod.io; 1 if mod.io
// can't be asked. list is a test's stand-in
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
  levelsWithNewerFile(downloaded, online).forEach((level) => say(updateLine(level)));
  return 0;
}
