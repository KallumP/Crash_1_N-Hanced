// c1x_tools download-level <id>: a level shared online, downloaded into
// level_src/ and built, for the launcher's Levels tab
import { join } from "node:path";
import { unzipLevel } from "./levelUnzip";
import { foldersOfLevel, removeLevelNote } from "./levelNote";
import { downloadFile } from "./download";
import { isProblem, type Answer } from "../scripts/answer";
import { countDownload, fetchOnlineLevel } from "../scripts/levelServer";

export interface DownloadCalls {
  fetchOnlineLevel: typeof fetchOnlineLevel;
  downloadFile: typeof downloadFile;
  countDownload: typeof countDownload;
  buildLevel: (name: string) => boolean; // whether it built
}

// what's said before a level's name once it's downloaded, before it's built, for the
// launcher to tell a level that didn't build from one that didn't download.
// online_levels.cpp has the same text, and a test checks the two are the same
export const DOWNLOADED_PREFIX = "downloaded ";

async function downloadedLevel(
  root: string,
  id: number,
  calls: DownloadCalls,
): Promise<Answer<{ folder: string; name: string; owner: string }>> {
  const level = await calls.fetchOnlineLevel(id);
  if (isProblem(level)) {
    return level;
  }
  const zip = await calls.downloadFile(level.zipUrl);
  if (isProblem(zip)) {
    return zip;
  }
  const unzipped = unzipLevel(root, level.folder, zip, { levelId: id, version: level.version });
  if (isProblem(unzipped)) {
    return unzipped;
  }
  return { folder: level.folder, name: level.name, owner: level.owner };
}

// returns the exit code, 1 if it didn't build. a download that can't be counted
// is still a download, and neither an update nor a level of userId's own is counted.
// a level userId uploaded is theirs, as it is once uploaded: its note goes
export async function downloadLevelCommand(
  root: string,
  id: number,
  say: (line: string) => void,
  calls: DownloadCalls,
  userId: string | null,
): Promise<number> {
  const isUpdate = foldersOfLevel(root, id).length > 0;
  const downloaded = await downloadedLevel(root, id, calls);
  if (isProblem(downloaded)) {
    say(`couldn't download level ${id}: ${downloaded.problem}`);
    return 1;
  }
  const isOwn = downloaded.owner === userId;
  if (isOwn) {
    removeLevelNote(join(root, downloaded.folder));
  } else if (!isUpdate) {
    await calls.countDownload(id);
  }
  say(`${DOWNLOADED_PREFIX}${downloaded.name} into level_src/${downloaded.folder}`);
  if (!calls.buildLevel(downloaded.folder)) {
    return 1;
  }
  return 0;
}
