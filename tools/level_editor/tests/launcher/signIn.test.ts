import { describe, expect, test } from "vitest";
import { emailSignInCodeCommand } from "../../launcher/signIn";
import type { Answer } from "../../scripts/answer";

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
