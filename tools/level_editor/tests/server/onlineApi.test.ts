import {
  existsSync,
  mkdirSync,
  mkdtempSync,
  readFileSync,
  rmSync,
  writeFileSync,
} from "node:fs";
import { tmpdir } from "node:os";
import { join } from "node:path";
import { afterEach, beforeEach, describe, expect, test } from "vitest";
import { onlineApi, type OnlineCalls } from "../../server/onlineApi";
import type { Account, OwnLevel } from "../../scripts/levelServer";
import type { SignIn } from "../../scripts/supabase";
import type { Problem } from "../../scripts/answer";

let repo: string;

// a repo whose level_src has one level source, 1_tide_ruins
beforeEach(() => {
  repo = mkdtempSync(join(tmpdir(), "editor-online-api-"));
  mkdirSync(join(repo, "level_src", "1_tide_ruins"), { recursive: true });
  writeFileSync(join(repo, "level_src", "1_tide_ruins", "tide_ruins.obj"), "o Floor\n");
});
afterEach(() => { rmSync(repo, { recursive: true, force: true }); });

const NOW = 1700000000; // seconds since 1970
const SIGN_IN: SignIn = { token: "token", refreshToken: "refresh", expires: NOW + 3600, userId: "user-1" };
const NEW_SIGN_IN: SignIn = { ...SIGN_IN, token: "new token", refreshToken: "new refresh" };
const ONLINE: OwnLevel = { id: 7, folder: "1_tide_ruins", version: 2 };
const JWT_EXPIRED: Problem = { problem: "JWT expired", signedOut: true };
const signInPath = () => join(repo, "online_sign_in.json");
const signIn = (expires = SIGN_IN.expires) =>
  writeFileSync(signInPath(), JSON.stringify({ ...SIGN_IN, expires }));

// stand-ins for the level server, answering as given (each call refused if it's in
// refused), and what they were sent
type StandInAnswers = Partial<{
  refused: Partial<Record<keyof OnlineCalls, Problem>>;
  own: OwnLevel | null;
  name: string | null;
}>;

function standInCalls(answers: StandInAnswers = {}) {
  const sent = {
    emails: [] as string[],
    codes: [] as { email: string; code: string }[],
    names: [] as { account: Account; name: string }[],
    refreshed: [] as string[],
    uploads: [] as { account: Account; name: string; title: string }[],
  };
  const answer = <T>(call: keyof OnlineCalls, value: T) => answers.refused?.[call] ?? value;
  const calls: OnlineCalls = {
    emailSignInCode: async (email) => {
      sent.emails.push(email);
      return answer("emailSignInCode", {});
    },
    signInWithCode: async (email, code) => {
      sent.codes.push({ email, code });
      return answer("signInWithCode", NEW_SIGN_IN);
    },
    refreshSignIn: async (refreshToken) => {
      sent.refreshed.push(refreshToken);
      return answer("refreshSignIn", NEW_SIGN_IN);
    },
    creatorName: async () => answer("creatorName", answers.name === undefined ? "crash" : answers.name),
    setCreatorName: async (account, name) => {
      sent.names.push({ account, name });
      return answer("setCreatorName", {});
    },
    findOwnLevel: async () => answer("findOwnLevel", answers.own ?? null),
    uploadLevel: async (account, _root, name, title) => {
      sent.uploads.push({ account, name, title });
      return answer("uploadLevel", { level: ONLINE, isNew: true });
    },
    now: () => NOW,
  };
  return { calls, sent };
}

// a request to the api: its method, its path after /api/online, and its body
function request(
  method: string,
  path: string,
  body: unknown = {},
  calls = standInCalls().calls,
) {
  return onlineApi(repo, method, path, async () => JSON.stringify(body), calls);
}
const json = (body: string | Buffer) => JSON.parse(body.toString());

describe("the editor's account on the level server", () => {
  test("isn't signed in without a sign-in", async () => {
    expect(json((await request("GET", "/account")).body)).toEqual({
      signedIn: false,
      creatorName: null,
    });
  });

  test("is signed in with a sign-in, with the player's creator name", async () => {
    signIn();
    expect(json((await request("GET", "/account")).body)).toEqual({
      signedIn: true,
      creatorName: "crash",
    });
  });

  test("has no creator name before the player picks one", async () => {
    signIn();
    const { calls } = standInCalls({ name: null });
    expect(json((await request("GET", "/account", {}, calls)).body)).toEqual({
      signedIn: true,
      creatorName: null,
    });
  });

  test("refreshes a sign-in that's run out", async () => {
    signIn(NOW);
    const { calls, sent } = standInCalls();
    await request("GET", "/account", {}, calls);
    expect(sent.refreshed).toEqual(["refresh"]);
  });

  test("keeps the refreshed sign-in", async () => {
    signIn(NOW);
    await request("GET", "/account");
    expect(json(readFileSync(signInPath()))).toEqual(NEW_SIGN_IN);
  });

  test("isn't signed in once the refresh is refused", async () => {
    signIn(NOW);
    const { calls } = standInCalls({
      refused: { refreshSignIn: { problem: "Invalid Refresh Token", signedOut: true } },
    });
    expect(json((await request("GET", "/account", {}, calls)).body)).toEqual({
      signedIn: false,
      creatorName: null,
    });
  });

  test("isn't signed in with a sign-in file that can't be read", async () => {
    writeFileSync(signInPath(), "{ not json");
    expect(json((await request("GET", "/account")).body)).toMatchObject({ signedIn: false });
  });

  test("POST /email has the level server email the code", async () => {
    const { calls, sent } = standInCalls();
    const response = await request("POST", "/email", { email: "me@example.com" }, calls);
    expect(response.status).toBe(200);
    expect(sent.emails).toEqual(["me@example.com"]);
  });

  test("POST /code signs in with the email and code, keeping the sign-in", async () => {
    const { calls, sent } = standInCalls();
    const response = await request("POST", "/code", { email: "me@example.com", code: "123456" }, calls);
    expect(json(response.body)).toEqual({ signedIn: true });
    expect(sent.codes).toEqual([{ email: "me@example.com", code: "123456" }]);
    expect(json(readFileSync(signInPath()))).toEqual(NEW_SIGN_IN);
  });

  test("POST /creator-name sets the player's creator name, signed in", async () => {
    signIn();
    const { calls, sent } = standInCalls();
    const response = await request("POST", "/creator-name", { name: "crash" }, calls);
    expect(json(response.body)).toEqual({ creatorName: "crash" });
    expect(sent.names).toEqual([{ account: SIGN_IN, name: "crash" }]);
  });

  test("POST /creator-name needs the player signed in", async () => {
    expect((await request("POST", "/creator-name", { name: "crash" })).status).toBe(401);
  });

  test("POST /sign-out forgets the sign-in", async () => {
    signIn();
    await request("POST", "/sign-out");
    expect(existsSync(signInPath())).toBe(false);
  });

  test("the level server's refusal of the code is a 400 saying why", async () => {
    const { calls } = standInCalls({
      refused: { signInWithCode: { problem: "Token has expired or is invalid" } },
    });
    const response = await request("POST", "/code", { email: "me@example.com", code: "000000" }, calls);
    expect([response.status, response.body.toString()]).toEqual([
      400,
      "Token has expired or is invalid",
    ]);
  });

  test("a step it doesn't have is not found", async () => {
    expect((await request("POST", "/password")).status).toBe(404);
  });

  test("a body that isn't json is a 400", async () => {
    const response = await onlineApi(
      repo,
      "POST",
      "/email",
      async () => "{ not json",
      standInCalls().calls,
    );
    expect(response.status).toBe(400);
  });
});

describe("a level online", () => {
  test("GET /levels/<name> is the player's level for it", async () => {
    signIn();
    const { calls } = standInCalls({ own: ONLINE });
    expect(json((await request("GET", "/levels/1_tide_ruins", {}, calls)).body)).toEqual({
      online: ONLINE,
    });
  });

  test("GET /levels/<name> is none when it isn't online", async () => {
    signIn();
    expect(json((await request("GET", "/levels/1_tide_ruins")).body)).toEqual({
      online: null,
    });
  });

  test("GET /levels/<name> is none when its first upload didn't finish", async () => {
    signIn();
    const { calls } = standInCalls({ own: { ...ONLINE, version: 0 } });
    expect(json((await request("GET", "/levels/1_tide_ruins", {}, calls)).body)).toEqual({
      online: null,
    });
  });

  test("POST /levels/<name>/upload uploads it as the player, titled by its folder's name", async () => {
    signIn();
    const { calls, sent } = standInCalls();
    await request("POST", "/levels/1_tide_ruins/upload", {}, calls);
    expect(sent.uploads).toEqual([{
      account: SIGN_IN,
      name: "1_tide_ruins",
      title: "Tide Ruins",
    }]);
  });

  test("POST /levels/<name>/upload titles it as its level.cfg does", async () => {
    signIn();
    writeFileSync(join(repo, "level_src", "1_tide_ruins", "level.cfg"), "title = Sunken Steps\n");
    const { calls, sent } = standInCalls();
    await request("POST", "/levels/1_tide_ruins/upload", {}, calls);
    expect(sent.uploads[0].title).toBe("Sunken Steps");
  });

  test("POST /levels/<name>/upload is the uploaded level", async () => {
    signIn();
    const response = await request("POST", "/levels/1_tide_ruins/upload");
    expect(json(response.body)).toEqual({ level: ONLINE, isNew: true });
  });

  test("needs the player signed in", async () => {
    const response = await request("POST", "/levels/1_tide_ruins/upload");
    expect([response.status, response.body.toString()]).toEqual([401, "Sign in first."]);
  });

  test("GET /levels/<name> is the level server's refusal, a 400 saying why", async () => {
    signIn();
    const { calls } = standInCalls({ refused: { findOwnLevel: { problem: "Too many requests." } } });
    const response = await request("GET", "/levels/1_tide_ruins", {}, calls);
    expect([response.status, response.body.toString()]).toEqual([400, "Too many requests."]);
  });

  test("the level server refusing the player's token signs them out, forgetting it", async () => {
    signIn();
    const { calls } = standInCalls({ refused: { uploadLevel: JWT_EXPIRED } });
    const response = await request("POST", "/levels/1_tide_ruins/upload", {}, calls);
    expect([response.status, response.body.toString()]).toEqual([401, "Sign in first."]);
    expect(existsSync(signInPath())).toBe(false);
  });

  test("a level that isn't in level_src is not found", async () => {
    signIn();
    expect((await request("GET", "/levels/nope")).status).toBe(404);
  });
});

describe("a request the api can't read", () => {
  test.each([
    ["/email", {}],
    ["/code", { email: "crash@example.com" }],
    ["/creator-name", {}],
  ])("POST %s without the field it needs is refused", async (path, body) => {
    signIn();
    expect((await request("POST", path, body)).status).toBe(400);
  });

  test("POST /creator-name without a name sets none", async () => {
    signIn();
    const { calls, sent } = standInCalls();
    await request("POST", "/creator-name", {}, calls);
    expect(sent.names).toEqual([]);
  });

  test("a path that isn't url encoding is refused", async () => {
    expect((await request("GET", "/levels/%")).status).toBe(400);
  });
});

describe("a refused or unreachable sign-in", () => {
  test("GET /account isn't signed in once the player's token is refused", async () => {
    signIn();
    const { calls } = standInCalls({ refused: { creatorName: JWT_EXPIRED } });
    expect(json((await request("GET", "/account", {}, calls)).body)).toMatchObject({ signedIn: false });
  });

  test("GET /account forgets a token that's refused", async () => {
    signIn();
    const { calls } = standInCalls({ refused: { creatorName: JWT_EXPIRED } });
    await request("GET", "/account", {}, calls);
    expect(existsSync(signInPath())).toBe(false);
  });

  test("GET /account is a 400 when a refresh can't reach the level server", async () => {
    signIn(NOW);
    const offline = { problem: "the level server couldn't be reached (offline)" };
    const { calls } = standInCalls({ refused: { refreshSignIn: offline } });
    expect((await request("GET", "/account", {}, calls)).status).toBe(400);
  });

  test("POST /creator-name forgets a token that's refused, answering 401", async () => {
    signIn();
    const { calls } = standInCalls({ refused: { setCreatorName: JWT_EXPIRED } });
    expect((await request("POST", "/creator-name", { name: "crash" }, calls)).status).toBe(401);
    expect(existsSync(signInPath())).toBe(false);
  });

  test("GET /levels/<name> forgets a token that's refused, answering 401", async () => {
    signIn();
    const { calls } = standInCalls({ refused: { findOwnLevel: JWT_EXPIRED } });
    expect((await request("GET", "/levels/1_tide_ruins", {}, calls)).status).toBe(401);
    expect(existsSync(signInPath())).toBe(false);
  });
});

describe("a creator name sent with spaces around it", () => {
  test("is set without them", async () => {
    signIn();
    const { calls, sent } = standInCalls();
    await request("POST", "/creator-name", { name: " crash " }, calls);
    expect(sent.names.map(({ name }) => name)).toEqual(["crash"]);
  });
});
