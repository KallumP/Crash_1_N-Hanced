// c1x_tools check-level-updates: the downloaded levels with a newer version
// online, one line each for the launcher's Levels tab to read
import { existsSync, readdirSync } from "node:fs";
import { join } from "node:path";
import { isProblem, type Answer } from "../scripts/answer";
import { listOnlineLevelsById, type OnlineLevel } from "../scripts/levelServer";
import { readLevelNote, type LevelNote } from "./levelNote";

// what's said before each level's line, which the launcher looks for.
// level_updates.cpp has the same text, and a test checks the two are the same
export const LEVEL_UPDATE_PREFIX = "level update: ";

interface DownloadedLevel extends LevelNote {
  folder: string;
}

function downloadedLevels(root: string): DownloadedLevel[] {
  if (!existsSync(root)) {
    return [];
  }
  return readdirSync(root).flatMap((name) => {
    const note = readLevelNote(join(root, name));
    if (!note) {
      return [];
    }
    return [{ folder: name, ...note }];
  });
}

const updateLine = ({ folder, levelId }: DownloadedLevel) =>
  `${LEVEL_UPDATE_PREFIX}${folder}\t${levelId}`;

// a level taken offline has none
function hasNewerVersion(
  level: DownloadedLevel,
  onlineVersions: Map<number, number>,
): boolean {
  const onlineVersion = onlineVersions.get(level.levelId);
  return onlineVersion !== undefined && onlineVersion > level.version;
}

function levelsWithNewerVersion(
  downloaded: DownloadedLevel[],
  online: OnlineLevel[],
): DownloadedLevel[] {
  const onlineVersions = new Map(online.map(({ id, version }) => [id, version]));
  return downloaded.filter((level) => hasNewerVersion(level, onlineVersions));
}

// says each level in level_src/ (root) with a newer version online; 1 if the
// level server can't be asked. list is a test's stand-in
export async function checkLevelUpdatesCommand(
  root: string,
  say: (line: string) => void,
  list: (ids: number[]) => Promise<Answer<OnlineLevel[]>> = listOnlineLevelsById,
): Promise<number> {
  const downloaded = downloadedLevels(root);
  if (downloaded.length === 0) {
    return 0;
  }
  const online = await list(downloaded.map(({ levelId }) => levelId));
  if (isProblem(online)) {
    say(`couldn't check the downloaded levels for updates: ${online.problem}`);
    return 1;
  }
  levelsWithNewerVersion(downloaded, online).forEach((level) => say(updateLine(level)));
  return 0;
}
