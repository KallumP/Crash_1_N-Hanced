// downloading a release of c1x for the launcher's new version button: its zip
// from GitHub, unzipped beside the player's c1x folder with their things copied in

import { dirname, resolve } from "node:path";
import { errorMessage } from "../src/errorMessage";
import { isProblem, type Answer } from "../scripts/answer";
import { downloadFile } from "./download";
import { copyPlayersThings } from "./playersThings";
import { isReleaseVersion } from "../scripts/releaseVersion";
import { unzipRelease } from "./releaseUnzip";
import { findReleaseZip } from "./releaseZip";

// what's asked of GitHub, or a test's stand-ins for it
type ReleaseCalls = {
  findReleaseZip: (version: string) => Promise<Answer<{ url: string }>>;
  downloadFile: (url: string) => Promise<Answer<Uint8Array>>;
};

// what's said before the new version's folder, which the launcher looks for.
// release_download.cpp has the same text, and a test checks the two are the same
export const RELEASE_INSTALLED_PREFIX = "installed release: ";

async function downloadReleaseZip(
  version: string,
  calls: ReleaseCalls,
): Promise<Answer<Uint8Array>> {
  const found = await calls.findReleaseZip(version);
  if (isProblem(found)) {
    return found;
  }
  return calls.downloadFile(found.url);
}

function installRelease(
  playersFolder: string,
  zip: Uint8Array,
  version: string,
): Answer<{ folder: string }> {
  try {
    const unzipped = unzipRelease(dirname(playersFolder), zip, version);
    if (!isProblem(unzipped)) {
      copyPlayersThings(playersFolder, unzipped.folder);
    }
    return unzipped;
  } catch (error) {
    return { problem: errorMessage(error) };
  }
}

// c1x_tools download-release <version>: downloads that release, unzipped beside
// repo (the player's c1x folder) with their things copied in, saying where (the
// line the launcher reads), or why it couldn't; returns the exit code, 1 if it couldn't
export async function downloadReleaseCommand(
  repo: string,
  version: string,
  say: (line: string) => void,
  calls: ReleaseCalls = { findReleaseZip, downloadFile },
): Promise<number> {
  if (!isReleaseVersion(version)) {
    say(`"${version}" isn't a version: it has to be two numbers, like 1.5`);
    return 1;
  }
  const zip = await downloadReleaseZip(version, calls);
  if (isProblem(zip)) {
    say(`couldn't download c1x ${version}: ${zip.problem}`);
    return 1;
  }
  const installed = installRelease(resolve(repo), zip, version);
  if (isProblem(installed)) {
    say(`couldn't install c1x ${version}: ${installed.problem}`);
    return 1;
  }
  say(`${RELEASE_INSTALLED_PREFIX}${installed.folder}`);
  return 0;
}
