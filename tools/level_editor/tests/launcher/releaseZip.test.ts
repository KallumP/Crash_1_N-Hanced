import { describe, expect, test } from "vitest";
import { findReleaseZip } from "../../launcher/releaseZip";

const DOWNLOADS = "https://github.com/KallumP/c1x/releases/download/v1.9";
const asset = (name: string) => ({ name, browser_download_url: `${DOWNLOADS}/${name}` });
const WINDOWS_ZIP = asset("crash_1_n-hanced_v1.9_windows.zip");
const LINUX_ZIP = asset("crash_1_n-hanced_v1.9_linux.zip");
const UNNAMED_ZIP = asset("c1x-1.9.zip");

// a stand-in for GitHub, answering with a release that has these files
const releaseWith = (assets: unknown[]) => async () =>
  new Response(JSON.stringify({ tag_name: "v1.9", assets }));

const NO_ZIP = { problem: "its release has no zip for this system" };

describe("a release's zip", () => {
  test("is asked of GitHub by the release's tag, a v before its version", async () => {
    const asked: string[] = [];
    await findReleaseZip("1.9", "win32", async (url) => {
      asked.push(url);
      return new Response("{}");
    });
    expect(asked).toEqual([
      "https://api.github.com/repos/KallumP/c1x/releases/tags/v1.9",
    ]);
  });

  test("is the one whose name ends with windows, on windows", async () => {
    const release = releaseWith([LINUX_ZIP, WINDOWS_ZIP]);
    expect(await findReleaseZip("1.9", "win32", release)).toEqual({
      url: WINDOWS_ZIP.browser_download_url,
    });
  });

  test("is the one whose name ends with linux, on linux", async () => {
    const release = releaseWith([WINDOWS_ZIP, LINUX_ZIP]);
    expect(await findReleaseZip("1.9", "linux", release)).toEqual({
      url: LINUX_ZIP.browser_download_url,
    });
  });

  test("is found by its system in capitals too", async () => {
    const capitalsZip = asset("Crash_1_N-Hanced_v1.9_Windows.ZIP");
    const release = releaseWith([LINUX_ZIP, capitalsZip]);
    expect(await findReleaseZip("1.9", "win32", release)).toEqual({
      url: capitalsZip.browser_download_url,
    });
  });

  test("is the only zip, when that names no system", async () => {
    const release = releaseWith([asset("notes.txt"), UNNAMED_ZIP]);
    expect(await findReleaseZip("1.9", "win32", release)).toEqual({
      url: UNNAMED_ZIP.browser_download_url,
    });
  });

  test("is a lone zip naming no system, on a system with none of its own", async () => {
    const release = releaseWith([UNNAMED_ZIP]);
    expect(await findReleaseZip("1.9", "darwin", release)).toEqual({
      url: UNNAMED_ZIP.browser_download_url,
    });
  });
});

describe("a release's zip that isn't found", () => {
  test("is one on a system with none of its own, when each zip names one", async () => {
    const release = releaseWith([WINDOWS_ZIP, LINUX_ZIP]);
    expect(await findReleaseZip("1.9", "darwin", release)).toEqual(NO_ZIP);
  });

  test("is one for another system only", async () => {
    const release = releaseWith([LINUX_ZIP]);
    expect(await findReleaseZip("1.9", "win32", release)).toEqual(NO_ZIP);
  });

  test("is one of several that name no system", async () => {
    const release = releaseWith([UNNAMED_ZIP, asset("c1x-1.9-extras.zip")]);
    expect(await findReleaseZip("1.9", "win32", release)).toEqual(NO_ZIP);
  });

  test("is one of a release with no files", async () => {
    const noFiles = async () => new Response(JSON.stringify({ tag_name: "v1.9" }));
    expect(await findReleaseZip("1.9", "win32", noFiles)).toEqual(NO_ZIP);
  });

  test("is one of a release GitHub doesn't have", async () => {
    const missing = async () => new Response("{}", { status: 404 });
    expect(await findReleaseZip("1.9", "win32", missing)).toEqual({
      problem: "GitHub answered 404",
    });
  });
});
