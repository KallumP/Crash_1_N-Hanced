import { existsSync, mkdirSync, mkdtempSync, readFileSync, rmSync, writeFileSync } from "node:fs";
import { tmpdir } from "node:os";
import { join } from "node:path";
import { afterEach, beforeEach, describe, expect, test } from "vitest";
import { DEV_BUILD_VERSION } from "../../scripts/releaseVersion";
import { levelsApiSavingAs } from "../../server/api";

let repo: string;

// a repo whose level_src has one level source, cave
beforeEach(() => {
  repo = mkdtempSync(join(tmpdir(), "editor-api-"));
  mkdirSync(join(repo, "level_src", "cave"), { recursive: true });
  writeFileSync(join(repo, "level_src", "cave", "cave.obj"), "o Floor\n");
});
afterEach(() => { rmSync(repo, { recursive: true, force: true }); });

const SAVING_AS = "1.9";

// a request to the api of an editor saving levels as SAVING_AS: its method, its path after /api/levels, and its body
const request = (method: string, path: string, body = "") =>
  levelsApiSavingAs(SAVING_AS)(repo, method, path, async () => body);
const text = (body: string | Buffer) => body.toString();
// the version cave's c1x_version.json says it was made on
const levelVersion = () =>
  JSON.parse(readFileSync(join(repo, "level_src", "cave", "c1x_version.json"), "utf8")).version;

describe("the level editor's api", () => {
  test("GET / lists the level sources", async () => {
    const response = await request("GET", "/");
    expect(response.status).toBe(200);
    expect(response.type).toBe("application/json");
    expect(JSON.parse(text(response.body)).map(({ name }: { name: string }) => name)).toEqual(["cave"]);
  });

  test("GET /<name>/files/<file> gives a file in its folder, by its type", async () => {
    const response = await request("GET", "/cave/files/cave.obj");
    expect(response).toMatchObject({ status: 200, type: "text/plain" });
    expect(text(response.body)).toBe("o Floor\n");
  });

  test("a file that isn't there is not found", async () => {
    expect((await request("GET", "/cave/files/nope.png")).status).toBe(404);
  });

  test("names in the path are url decoded", async () => {
    writeFileSync(join(repo, "level_src", "cave", "my song.mp3"), "song");
    expect((await request("GET", "/cave/files/my%20song.mp3")).status).toBe(200);
  });

  test("GET /<name>/objects is its objects.json, and PUT saves it", async () => {
    expect(text((await request("GET", "/cave/objects")).body)).toBe("[]\n");
    expect((await request("PUT", "/cave/objects", '[{"kind": "spawn", "at": [0, 0, 0]}]')).status).toBe(200);
    expect(readFileSync(join(repo, "level_src", "cave", "objects.json"), "utf8")).toBe('[{"kind": "spawn", "at": [0, 0, 0]}]');
  });

  test("objects that aren't json are refused, with why", async () => {
    const response = await request("PUT", "/cave/objects", "[{");
    expect(response.status).toBe(400);
    expect(text(response.body)).toMatch(/JSON/);
  });

  test("GET /<name>/cfg is its level.cfg's settings, and PUT sets them", async () => {
    expect(JSON.parse(text((await request("GET", "/cave/cfg")).body))).toMatchObject({ turn: 0, scale: 400 });
    expect((await request("PUT", "/cave/cfg", JSON.stringify({ turn: 90, scale: 800 }))).status).toBe(200);
    expect(readFileSync(join(repo, "level_src", "cave", "level.cfg"), "utf8")).toMatch(/turn = 90\nscale = 800/);
  });

  test("saving its objects marks it with the version the editor saves as", async () => {
    await request("PUT", "/cave/objects", "[]");
    expect(levelVersion()).toBe(SAVING_AS);
  });

  test("saving its settings marks it with the version the editor saves as", async () => {
    await request("PUT", "/cave/cfg", JSON.stringify({ turn: 90, scale: 800 }));
    expect(levelVersion()).toBe(SAVING_AS);
  });

  test("a dev build saving it keeps the release it was made on", async () => {
    writeFileSync(join(repo, "level_src", "cave", "c1x_version.json"), `{"version":"1.8"}\n`);
    await levelsApiSavingAs(DEV_BUILD_VERSION)(repo, "PUT", "/cave/objects", async () => "[]");
    expect(levelVersion()).toBe("1.8");
  });

  test("saving its objects succeeds when its version file can't be written", async () => {
    mkdirSync(join(repo, "level_src", "cave", "c1x_version.json"));
    expect((await request("PUT", "/cave/objects", "[]")).status).toBe(200);
  });

  test("a refused save of its objects leaves it with no version", async () => {
    await request("PUT", "/cave/objects", "not json");
    expect(existsSync(join(repo, "level_src", "cave", "c1x_version.json"))).toBe(false);
  });

  test("a dev build saving one with no version marks it as dev", async () => {
    await levelsApiSavingAs(DEV_BUILD_VERSION)(repo, "PUT", "/cave/objects", async () => "[]");
    expect(levelVersion()).toBe(DEV_BUILD_VERSION);
  });

  test("POST /<name>/boot sets settings.cfg to boot into it", async () => {
    expect((await request("POST", "/cave/boot")).status).toBe(200);
    expect(readFileSync(join(repo, "settings.cfg"), "utf8")).toMatch(/^boot_level = cave$/m);
  });

  test("POST /<name>/build builds it, saying how it went", async () => {
    // without the game's files in streams/ there's nothing to build from
    const response = await request("POST", "/cave/build");
    expect(response.status).toBe(200);
    expect(JSON.parse(text(response.body))).toMatchObject({
      ok: false,
      output: expect.any(String),
    });
  });

  test("a level source that isn't there is refused", async () => {
    expect((await request("POST", "/nope/build")).status).toBe(400);
  });

  test("anything else is not found", async () => {
    expect((await request("DELETE", "/cave/objects")).status).toBe(404);
    expect((await request("GET", "/cave/nothing")).status).toBe(404);
  });
});
