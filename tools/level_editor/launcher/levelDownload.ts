// c1x_tools download-level <id>: a level shared on mod.io, downloaded into
// level_src/ and built, for the launcher's Levels tab
import { unzipLevel } from "./levelUnzip";
import { downloadFile } from "./download";
import { isProblem, type Answer, type Problem } from "../scripts/answer";
import { authorizationHeader, fetchOnlineLevel } from "../scripts/modio";

// mod.io's calls, the player's sign-in and the level build, or a test's stand-ins for them
export interface DownloadCalls {
  fetchOnlineLevel: typeof fetchOnlineLevel;
  // always given the headers, unlike downloadFile, so a download can't forget the sign-in
  downloadFile: (
    url: string,
    headers: Record<string, string>,
  ) => ReturnType<typeof downloadFile>;
  signedInToken: () => string | null; // the player's saved sign-in, if it hasn't run out
  forgetSignIn: () => void;
  buildLevel: (name: string) => boolean; // whether it built
}

// what's said before a level's name once it's downloaded, before it's built, for the
// launcher to tell a level that didn't build from one that didn't download.
// online_levels.c has the same text, and a test checks the two are the same
export const DOWNLOADED_PREFIX = "downloaded ";

// what the tools say when a level's file is refused to a player who hasn't signed
// in, for the launcher to ask them to. sign_in.c has the same text, and a test
// checks the two are the same
export const SIGN_IN_TO_DOWNLOAD = "sign in to mod.io to download this level";

// how mod.io refuses a file to a player who isn't signed in, while the game isn't live
const REFUSED_WITHOUT_SIGN_IN = [401, 403, 404];
// how it refuses a saved sign-in it no longer takes
const REJECTED_SIGN_IN = 401;

// signed in, mod.io gives a level's file even while the game isn't live
function signInHeaders(token: string | null): Record<string, string> {
  if (!token) {
    return {};
  }
  return authorizationHeader(token);
}

// the level mod modId is, unzipped into level_src/ (root): its name there and on mod.io
async function downloadedLevel(
  root: string,
  modId: number,
  token: string | null,
  calls: DownloadCalls,
): Promise<Answer<{ folder: string; name: string }>> {
  const level = await calls.fetchOnlineLevel(modId);
  if (isProblem(level)) {
    return level;
  }
  const zip = await calls.downloadFile(level.fileUrl, signInHeaders(token));
  if (isProblem(zip)) {
    return zip;
  }
  const unzipped = unzipLevel(root, zip, { modId, fileId: level.fileId });
  if (isProblem(unzipped)) {
    return unzipped;
  }
  return { folder: unzipped.name, name: level.name };
}

// whether signing in (again, if the player had) would get the file mod.io refused
function needsSignIn(problem: Problem, token: string | null): boolean {
  if (problem.status === undefined) {
    return false;
  }
  if (token) {
    return problem.status === REJECTED_SIGN_IN;
  }
  return REFUSED_WITHOUT_SIGN_IN.includes(problem.status);
}

// downloads the level mod modId into level_src/ (root) and builds it, saying
// what it did or why it couldn't; returns the exit code, 1 if it didn't build
export async function downloadLevelCommand(
  root: string,
  modId: number,
  say: (line: string) => void,
  calls: DownloadCalls,
): Promise<number> {
  const token = calls.signedInToken();
  const downloaded = await downloadedLevel(root, modId, token, calls);
  if (isProblem(downloaded) && needsSignIn(downloaded, token)) {
    calls.forgetSignIn();
    say(SIGN_IN_TO_DOWNLOAD);
    return 1;
  }
  if (isProblem(downloaded)) {
    say(`couldn't download level ${modId}: ${downloaded.problem}`);
    return 1;
  }
  say(`${DOWNLOADED_PREFIX}${downloaded.name} into level_src/${downloaded.folder}`);
  if (!calls.buildLevel(downloaded.folder)) {
    return 1;
  }
  return 0;
}
