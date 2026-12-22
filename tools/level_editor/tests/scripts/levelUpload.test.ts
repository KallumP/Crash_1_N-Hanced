import { afterEach, beforeEach, describe, expect, test } from "vitest";
import { existsSync, mkdirSync, mkdtempSync, rmSync, writeFileSync } from "node:fs";
import { tmpdir } from "node:os";
import { join } from "node:path";
import { unzipSync } from "fflate";
import { uploadLevel, type UploadCalls } from "../../scripts/levelUpload";
import type { Account, LevelUpload, NewLevel, OwnLevel } from "../../scripts/levelServer";

let root: string; // a stand-in for level_src/

beforeEach(() => {
  root = mkdtempSync(join(tmpdir(), "level_src-"));
  mkdirSync(join(root, "my_level"));
  writeFileSync(join(root, "my_level", "my_level.obj"), "v 0 0 0");
});
afterEach(() => { rmSync(root, { recursive: true, force: true }); });

const ACCOUNT: Account = { token: "token", userId: "user-1" };
const TITLE = "My Level";
const ONLINE: OwnLevel = { id: 7, folder: "my_level", version: 2 };
const NEW_LEVEL: OwnLevel = { id: 8, folder: "my_level", version: 0 };
const versionAfter = (level: OwnLevel) => ({ ...level, version: level.version + 1 });

// stand-ins for the level server's calls: the player has the level own (or none),
// and each call answers as given; what they were sent is kept
type Refusals = Partial<Record<keyof UploadCalls, { problem: string }>>;

function standInServer(own: OwnLevel | null, answers: Refusals = {}) {
  const sent = {
    newLevels: [] as NewLevel[],
    versions: [] as (LevelUpload & { level: OwnLevel })[],
    accounts: [] as Account[],
  };
  const server: UploadCalls = {
    findOwnLevel: async (account) => {
      sent.accounts.push(account);
      return answers.findOwnLevel ?? own;
    },
    addLevel: async (account, level) => {
      sent.accounts.push(account);
      sent.newLevels.push(level);
      return answers.addLevel ?? NEW_LEVEL;
    },
    addLevelVersion: async (account, level, upload) => {
      sent.accounts.push(account);
      sent.versions.push({ ...upload, level });
      return answers.addLevelVersion ?? versionAfter(level);
    },
  };
  return { server, sent };
}

describe("uploading a level that isn't online yet", () => {
  test("adds it as a new level, with its name and folder name", async () => {
    const { server, sent } = standInServer(null);
    await uploadLevel(ACCOUNT, root, "my_level", TITLE, server);
    expect(sent.newLevels).toEqual([{ name: TITLE, folder: "my_level" }]);
  });

  test("adds its zip as the new level's first version", async () => {
    const { server, sent } = standInServer(null);
    await uploadLevel(ACCOUNT, root, "my_level", TITLE, server);
    expect(sent.versions.map((version) => version.level)).toEqual([NEW_LEVEL]);
  });

  test("sends the level's folder as its zip", async () => {
    const { server, sent } = standInServer(null);
    await uploadLevel(ACCOUNT, root, "my_level", TITLE, server);
    expect(Object.keys(unzipSync(sent.versions[0].zip))).toEqual(["my_level/my_level.obj"]);
  });

  test("is the new level at its first version, said to be new", async () => {
    const { server } = standInServer(null);
    expect(await uploadLevel(ACCOUNT, root, "my_level", TITLE, server)).toEqual({
      level: versionAfter(NEW_LEVEL),
      isNew: true,
    });
  });

  test("signs each call in as the player", async () => {
    const { server, sent } = standInServer(null);
    await uploadLevel(ACCOUNT, root, "my_level", TITLE, server);
    expect(sent.accounts).toEqual([ACCOUNT, ACCOUNT, ACCOUNT]);
  });
});

describe("uploading a level whose first upload didn't finish", () => {
  const UNFINISHED: OwnLevel = { ...NEW_LEVEL, version: 0 };

  test("adds its zip to the level it has", async () => {
    const { server, sent } = standInServer(UNFINISHED);
    await uploadLevel(ACCOUNT, root, "my_level", TITLE, server);
    expect(sent.newLevels).toEqual([]);
  });

  test("is said to be new", async () => {
    const { server } = standInServer(UNFINISHED);
    expect(await uploadLevel(ACCOUNT, root, "my_level", TITLE, server)).toMatchObject({
      isNew: true,
    });
  });
});

describe("uploading a level that's already online", () => {
  test("adds no new level", async () => {
    const { server, sent } = standInServer(ONLINE);
    await uploadLevel(ACCOUNT, root, "my_level", TITLE, server);
    expect(sent.newLevels).toEqual([]);
  });

  test("adds its zip as the next version of the level it has", async () => {
    const { server, sent } = standInServer(ONLINE);
    await uploadLevel(ACCOUNT, root, "my_level", TITLE, server);
    expect(sent.versions.map((version) => version.level)).toEqual([ONLINE]);
  });

  test("sends its title with its next version", async () => {
    const { server, sent } = standInServer(ONLINE);
    await uploadLevel(ACCOUNT, root, "my_level", TITLE, server);
    expect(sent.versions.map((version) => version.title)).toEqual(["My Level"]);
  });

  test("sends the c1x version its version file says", async () => {
    const { server, sent } = standInServer(ONLINE);
    writeFileSync(join(root, "my_level", "c1x_version.json"), `{"version":"1.9"}\n`);
    await uploadLevel(ACCOUNT, root, "my_level", TITLE, server);
    expect(sent.versions[0].c1xVersion).toBe("1.9");
  });

  test("sends no c1x version without a version file", async () => {
    const { server, sent } = standInServer(ONLINE);
    await uploadLevel(ACCOUNT, root, "my_level", TITLE, server);
    expect(sent.versions[0].c1xVersion).toBeNull();
  });

  const sentVersionFor = async (fileText: string) => {
    const { server, sent } = standInServer(ONLINE);
    writeFileSync(join(root, "my_level", "c1x_version.json"), fileText);
    await uploadLevel(ACCOUNT, root, "my_level", TITLE, server);
    return sent.versions[0].c1xVersion;
  };

  test("sends no c1x version when its version file says something other than a release or dev", async () => {
    expect(await sentVersionFor(`{"version":"banana"}\n`)).toBeNull();
  });

  test("sends dev when its version file says a dev build", async () => {
    expect(await sentVersionFor(`{"version":"dev"}\n`)).toBe("dev");
  });

  test("sends a release as long as the levels table takes", async () => {
    expect(await sentVersionFor(`{"version":"1.1234567890123"}\n`)).toBe("1.1234567890123");
  });

  test("sends no c1x version longer than the levels table takes", async () => {
    expect(await sentVersionFor(`{"version":"1.12345678901234"}\n`)).toBeNull();
  });

  test("sends no c1x version when its version file gives a number, not text", async () => {
    expect(await sentVersionFor(`{"version":1.9}\n`)).toBeNull();
  });

  test("is the level at its next version, not said to be new", async () => {
    const { server } = standInServer(ONLINE);
    expect(await uploadLevel(ACCOUNT, root, "my_level", TITLE, server)).toEqual({
      level: versionAfter(ONLINE),
      isNew: false,
    });
  });
});

describe("uploading a level whose folder the game can't boot", () => {
  beforeEach(() => {
    mkdirSync(join(root, "my level"));
    writeFileSync(join(root, "my level", "my_level.obj"), "v 0 0 0");
  });

  test("says to rename its folder", async () => {
    const { server } = standInServer(null);
    expect(await uploadLevel(ACCOUNT, root, "my level", TITLE, server)).toEqual({
      problem: "Rename the level's folder, my level, to only letters, digits, _ and - "
        + "first: otherwise players can't download it.",
    });
  });

  test("asks the level server nothing", async () => {
    const { server, sent } = standInServer(null);
    await uploadLevel(ACCOUNT, root, "my level", TITLE, server);
    expect(sent.accounts).toEqual([]);
  });
});

describe("uploading a level that comes with Crash 1 N-Hanced", () => {
  beforeEach(() => {
    writeFileSync(join(root, "included_levels.txt"), "# the levels that come with c1x\nmy_level\n");
  });

  test("says it can't be uploaded", async () => {
    const { server } = standInServer(null);
    expect(await uploadLevel(ACCOUNT, root, "my_level", TITLE, server)).toEqual({
      problem: "This level comes with Crash 1 N-Hanced, so it can't be uploaded.",
    });
  });

  test("asks the level server nothing", async () => {
    const { server, sent } = standInServer(null);
    await uploadLevel(ACCOUNT, root, "my_level", TITLE, server);
    expect(sent.accounts).toEqual([]);
  });
});

describe("uploading a level bigger once unzipped than a download takes", () => {
  const ONE_MB = 1024 * 1024;

  beforeEach(() => {
    writeFileSync(join(root, "my_level", "rock.png"), new Uint8Array(ONE_MB));
  });

  test("says it's too big to share", async () => {
    const { server } = standInServer(null);
    expect(await uploadLevel(ACCOUNT, root, "my_level", TITLE, server, ONE_MB)).toEqual({
      problem: "The level is more than 1 MB once unzipped, too big to share.",
    });
  });

  test("asks the level server nothing", async () => {
    const { server, sent } = standInServer(null);
    await uploadLevel(ACCOUNT, root, "my_level", TITLE, server, ONE_MB);
    expect(sent.accounts).toEqual([]);
  });
});

describe("uploading a level the level server refuses", () => {
  test("is why the server couldn't say if it's online", async () => {
    const { server, sent } = standInServer(
      null,
      { findOwnLevel: { problem: "expired" } },
    );
    expect(await uploadLevel(ACCOUNT, root, "my_level", TITLE, server)).toEqual({
      problem: "expired",
    });
    expect(sent.versions).toEqual([]);
  });

  test("is why the server didn't add the level, adding no version", async () => {
    const { server, sent } = standInServer(
      null,
      { addLevel: { problem: "duplicate key value" } },
    );
    expect(await uploadLevel(ACCOUNT, root, "my_level", TITLE, server)).toEqual({
      problem: "duplicate key value",
    });
    expect(sent.versions).toEqual([]);
  });

  test("is why the server didn't add its version", async () => {
    const { server } = standInServer(ONLINE, { addLevelVersion: { problem: "zip too big" } });
    expect(await uploadLevel(ACCOUNT, root, "my_level", TITLE, server)).toEqual({
      problem: "zip too big",
    });
  });
});

describe("uploading a downloaded level", () => {
  const NOTE = join("my_level", ".online_level.json");
  beforeEach(() => {
    writeFileSync(join(root, NOTE), JSON.stringify({ levelId: 1, version: 1 }));
  });

  test("makes it the player's own: its download note goes", async () => {
    const { server } = standInServer(null);
    await uploadLevel(ACCOUNT, root, "my_level", TITLE, server);
    expect(existsSync(join(root, NOTE))).toBe(false);
  });

  test("keeps its download note when the server refuses it", async () => {
    const { server } = standInServer(null, { addLevelVersion: { problem: "zip too big" } });
    await uploadLevel(ACCOUNT, root, "my_level", TITLE, server);
    expect(existsSync(join(root, NOTE))).toBe(true);
  });
});
