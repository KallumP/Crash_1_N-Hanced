// c1x_tools download-level <id>: a level shared online, downloaded into
// level_src/ and built, for the launcher's Levels tab
import { unzipLevel } from "./levelUnzip";
import { foldersOfLevel } from "./levelNote";
import { downloadFile } from "./download";
import { isProblem, type Answer } from "../scripts/answer";
import { countDownload, fetchOnlineLevel } from "../scripts/levelServer";

// the level server's calls and the level build, or a test's stand-ins for them
export interface DownloadCalls {
  fetchOnlineLevel: typeof fetchOnlineLevel;
  downloadFile: (url: string) => ReturnType<typeof downloadFile>;
  countDownload: typeof countDownload;
  buildLevel: (name: string) => boolean; // whether it built
}

// what's said before a level's name once it's downloaded, before it's built, for the
// launcher to tell a level that didn't build from one that didn't download.
// online_levels.c has the same text, and a test checks the two are the same
export const DOWNLOADED_PREFIX = "downloaded ";

// the online level id, unzipped into level_src/ (root): its name there and online
async function downloadedLevel(
  root: string,
  id: number,
  calls: DownloadCalls,
): Promise<Answer<{ folder: string; name: string }>> {
  const level = await calls.fetchOnlineLevel(id);
  if (isProblem(level)) {
    return level;
  }
  const zip = await calls.downloadFile(level.zipUrl);
  if (isProblem(zip)) {
    return zip;
  }
  const unzipped = unzipLevel(root, zip, { levelId: id, version: level.version });
  if (isProblem(unzipped)) {
    return unzipped;
  }
  return { folder: unzipped.name, name: level.name };
}

// downloads the online level id into level_src/ (root) and builds it, saying
// what it did or why it couldn't; returns the exit code, 1 if it didn't build.
// a download that can't be counted is still a download, and an update isn't counted
export async function downloadLevelCommand(
  root: string,
  id: number,
  say: (line: string) => void,
  calls: DownloadCalls,
): Promise<number> {
  const isUpdate = foldersOfLevel(root, id).length > 0;
  const downloaded = await downloadedLevel(root, id, calls);
  if (isProblem(downloaded)) {
    say(`couldn't download level ${id}: ${downloaded.problem}`);
    return 1;
  }
  if (!isUpdate) {
    await calls.countDownload(id);
  }
  say(`${DOWNLOADED_PREFIX}${downloaded.name} into level_src/${downloaded.folder}`);
  if (!calls.buildLevel(downloaded.folder)) {
    return 1;
  }
  return 0;
}
