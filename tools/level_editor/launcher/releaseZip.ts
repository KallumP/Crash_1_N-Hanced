// which of a release's zips on GitHub is this system's: the one whose name ends
// with the system, whatever the rest of its name is
import { isProblem, type Answer } from "../scripts/answer";
import type { Fetch } from "../scripts/fetch";
import { askGitHubAboutRelease } from "./githubRelease";

type ReleaseZip = { name: string; url: string };
type ZipAsset = { name: string; browser_download_url: string };

const SYSTEM_NAMES: Partial<Record<NodeJS.Platform, string>> = {
  win32: "windows",
  linux: "linux",
};

const isZipAsset = (asset: unknown): asset is ZipAsset => {
  const { name, browser_download_url: url } = (asset ?? {}) as Partial<ZipAsset>;
  return typeof name === "string" && name.endsWith(".zip") && typeof url === "string";
};

function zipsIn(release: unknown): ReleaseZip[] {
  const assets = (release as { assets?: unknown } | null)?.assets;
  if (!Array.isArray(assets)) {
    return [];
  }
  return assets
    .filter(isZipAsset)
    .map((asset) => ({ name: asset.name, url: asset.browser_download_url }));
}

const isNamedFor = (zip: ReleaseZip, systemName: string) =>
  zip.name.toLowerCase().endsWith(`${systemName}.zip`);
const namesASystem = (zip: ReleaseZip) =>
  Object.values(SYSTEM_NAMES).some((systemName) => isNamedFor(zip, systemName));

function zipNamedFor(
  zips: ReleaseZip[],
  systemName: string | undefined,
): ReleaseZip | undefined {
  if (systemName === undefined) {
    return undefined;
  }
  return zips.find((zip) => isNamedFor(zip, systemName));
}

function zipForSystem(
  zips: ReleaseZip[],
  system: NodeJS.Platform,
): ReleaseZip | undefined {
  const named = zipNamedFor(zips, SYSTEM_NAMES[system]);
  if (named) {
    return named;
  }
  // a release made before its zip named a system has one zip, which is taken
  if (zips.length === 1 && !namesASystem(zips[0])) {
    return zips[0];
  }
  return undefined;
}

export async function findReleaseZip(
  version: string,
  system: NodeJS.Platform = process.platform,
  fetchUrl: Fetch = fetch,
): Promise<Answer<{ url: string }>> {
  const release = await askGitHubAboutRelease(`tags/v${version}`, fetchUrl);
  if (isProblem(release)) {
    return release;
  }
  const zip = zipForSystem(zipsIn(release.body), system);
  if (!zip) {
    return { problem: "its release has no zip for this system" };
  }
  return { url: zip.url };
}
