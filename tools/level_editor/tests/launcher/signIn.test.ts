import { afterEach, beforeEach, describe, expect, test } from "vitest";
import { mkdtempSync, rmSync } from "node:fs";
import { tmpdir } from "node:os";
import { join } from "node:path";
import { emailSignInCodeCommand, signInWithCodeCommand } from "../../launcher/signIn";
import type { Answer } from "../../scripts/answer";
import type { SignIn } from "../../scripts/modio";
import { signedInToken } from "../../scripts/savedSignIn";

let repo: string; // a stand-in for c1x's folder, where the sign-in is saved

beforeEach(() => { repo = mkdtempSync(join(tmpdir(), "c1x-")); });
afterEach(() => { rmSync(repo, { recursive: true, force: true }); });

const EMAIL = "crash@example.com";

// says the command's lines into said, with mod.io's answer to the email stood in by answer
async function emailCode(answer: Answer<object>) {
  const said: string[] = [];
  const asked: string[] = [];
  const emailSignInCode = async (email: string) => {
    asked.push(email);
    return answer;
  };
  const say = (line: string) => said.push(line);
  const exitCode = await emailSignInCodeCommand(EMAIL, say, emailSignInCode);
  return { exitCode, said, asked };
}

describe("emailing a sign-in code", () => {
  test("asks mod.io to email it to the address given", async () => {
    expect((await emailCode({})).asked).toEqual([EMAIL]);
  });

  test("says where it went", async () => {
    const { exitCode, said } = await emailCode({});
    expect({ exitCode, said }).toEqual({
      exitCode: 0,
      said: [`emailed a sign-in code to ${EMAIL}`],
    });
  });

  test("says why mod.io couldn't email it, and fails", async () => {
    const { exitCode, said } = await emailCode({ problem: "That email isn't valid." });
    expect({ exitCode, said }).toEqual({
      exitCode: 1,
      said: ["couldn't email a sign-in code: That email isn't valid."],
    });
  });
});

const SIGN_IN: SignIn = { token: "abc", expires: 2000000000 };
const NOW = 1900000000; // before SIGN_IN runs out

// signs in with a code, with mod.io's answer to it stood in by answer
async function signInWith(answer: Answer<SignIn>) {
  const said: string[] = [];
  const asked: string[] = [];
  const signInWithCode = async (code: string) => {
    asked.push(code);
    return answer;
  };
  const say = (line: string) => said.push(line);
  const exitCode = await signInWithCodeCommand(repo, "12345", say, signInWithCode);
  return { exitCode, said, asked };
}

describe("signing in with a code", () => {
  test("gives mod.io the code", async () => {
    expect((await signInWith(SIGN_IN)).asked).toEqual(["12345"]);
  });

  test("saves the sign-in, for downloads to send", async () => {
    await signInWith(SIGN_IN);
    expect(signedInToken(repo, NOW)).toBe("abc");
  });

  test("says it signed in", async () => {
    const { exitCode, said } = await signInWith(SIGN_IN);
    expect({ exitCode, said }).toEqual({ exitCode: 0, said: ["signed in to mod.io"] });
  });

  test("says why mod.io refused the code, and fails", async () => {
    const { exitCode, said } = await signInWith({ problem: "That code isn't valid." });
    expect({ exitCode, said }).toEqual({
      exitCode: 1,
      said: ["couldn't sign in: That code isn't valid."],
    });
  });

  test("saves nothing when mod.io refused the code", async () => {
    await signInWith({ problem: "That code isn't valid." });
    expect(signedInToken(repo, NOW)).toBeNull();
  });
});
