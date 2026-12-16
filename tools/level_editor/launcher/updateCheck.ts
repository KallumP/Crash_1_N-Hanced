// c1x_tools check-update <version>: whether GitHub has a release of c1x newer
// than version, the one the launcher was built as (see doc/releasing.md)
import { isProblem } from "../scripts/answer";
import type { Fetch } from "../scripts/fetch";
import { askGitHubAboutRelease } from "./githubRelease";

// GitHub's latest release by its tag, such as v1.4, or why it can't be told
export type LatestRelease = { tag: string } | { problem: string };

// what's said before a newer release's version, which the launcher looks for.
// newer_release.c has the same text, and a test checks the two are the same
export const NEWER_RELEASE_PREFIX = "newer release: ";

// a version's two numbers, from 1.4 or a tag such as v1.4; none if it isn't one
export function versionNumbers(version: string): [number, number] | undefined {
  const match = /^v?(\d+)\.(\d+)$/.exec(version);
  if (!match) {
    return undefined;
  }
  return [Number(match[1]), Number(match[2])];
}

export function isNewer(release: string, than: string): boolean {
  const releaseNumbers = versionNumbers(release);
  const thanNumbers = versionNumbers(than);
  if (!releaseNumbers || !thanNumbers) {
    return false;
  }
  const [releaseMajor, releaseMinor] = releaseNumbers;
  const [thanMajor, thanMinor] = thanNumbers;
  if (releaseMajor !== thanMajor) {
    return releaseMajor > thanMajor;
  }
  return releaseMinor > thanMinor;
}

// the tag in GitHub's answer about a release, if it has one
function tagIn(answer: unknown): string | undefined {
  const tag = (answer as { tag_name?: unknown } | null)?.tag_name;
  if (typeof tag !== "string") {
    return undefined;
  }
  return tag;
}

// c1x's latest release on GitHub (not a draft or a pre-release)
export async function latestRelease(fetchUrl: Fetch = fetch): Promise<LatestRelease> {
  const latest = await askGitHubAboutRelease("latest", fetchUrl);
  if (isProblem(latest)) {
    return latest;
  }
  const tag = tagIn(latest.body);
  if (tag === undefined) {
    return { problem: "GitHub's answer has no tag" };
  }
  return { tag };
}

// says whether there's a release newer than version: the line the launcher
// reads if there is one, and otherwise that there isn't, or why it can't tell.
// returns the exit code, 1 when it can't tell. askLatest is a test's stand-in
export async function checkUpdate(
  version: string,
  say: (line: string) => void,
  askLatest: () => Promise<LatestRelease> = latestRelease,
): Promise<number> {
  if (!versionNumbers(version)) {
    say(`"${version}" isn't a version: it has to be two numbers, like 1.3`);
    return 1;
  }
  const latest = await askLatest();
  if ("problem" in latest) {
    say(`couldn't tell the latest release: ${latest.problem}`);
    return 1;
  }
  const latestNumbers = versionNumbers(latest.tag);
  if (!latestNumbers) {
    say(`couldn't tell the latest release: its tag "${latest.tag}" isn't a version`);
    return 1;
  }
  if (!isNewer(latest.tag, version)) {
    say(`no release is newer than ${version}`);
    return 0;
  }
  say(`${NEWER_RELEASE_PREFIX}${latestNumbers.join(".")}`);
  return 0;
}
