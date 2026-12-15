// c1x_tools download-level <id>: a level shared online, downloaded into
// level_src/ and built, for the launcher's Levels tab
import { unzipLevel } from "./levelUnzip";
import { foldersOfLevel } from "./levelNote";
import { downloadFile } from "./download";
import { isProblem, type Answer } from "../scripts/answer";
import { countDownload, fetchOnlineLevel, isOwnedBy } from "../scripts/levelServer";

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
// what's said before its folder, for the launcher to tell which folder it went into
export const DOWNLOADED_INTO = " into level_src/";

async function downloadedLevel(
  root: string,
  id: number,
  calls: DownloadCalls,
  userId: string | null,
): Promise<Answer<{ folder: string; name: string; isOwn: boolean }>> {
  const level = await calls.fetchOnlineLevel(id);
  if (isProblem(level)) {
    return level;
  }
  const zip = await calls.downloadFile(level.zipUrl);
  if (isProblem(zip)) {
    return zip;
  }
  const isOwn = isOwnedBy(level, userId);
  const unzipped = unzipLevel(root, level.folder, zip, { levelId: id, version: level.version }, { isOwn });
  if (isProblem(unzipped)) {
    return unzipped;
  }
  return { folder: level.folder, name: level.name, isOwn };
}

// returns the exit code, 1 if it didn't build. a download that can't be counted
// is still a download; an update, or a level userId uploaded, isn't counted
export async function downloadLevelCommand(
  root: string,
  id: number,
  userId: string | null,
  say: (line: string) => void,
  calls: DownloadCalls,
): Promise<number> {
  const isUpdate = foldersOfLevel(root, id).length > 0;
  const downloaded = await downloadedLevel(root, id, calls, userId);
  if (isProblem(downloaded)) {
    say(`couldn't download level ${id}: ${downloaded.problem}`);
    return 1;
  }
  if (!downloaded.isOwn && !isUpdate) {
    await calls.countDownload(id);
  }
  say(`${DOWNLOADED_PREFIX}${downloaded.name}${DOWNLOADED_INTO}${downloaded.folder}`);
  if (!calls.buildLevel(downloaded.folder)) {
    return 1;
  }
  return 0;
}
