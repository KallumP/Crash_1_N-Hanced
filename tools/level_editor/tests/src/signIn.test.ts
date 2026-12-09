import { readFileSync } from "node:fs";
import { fileURLToPath } from "node:url";
import { describe, expect, test } from "vitest";
import {
  codeSentText,
  displayNameProblem,
  emailProblem,
  NAME_LENGTH,
  signInCodeProblem,
  typedSignInCode,
} from "../../src/signIn";

describe("the email to sign in with", () => {
  test("is fine with something before and after an @", () => {
    expect(emailProblem("me@example.com")).toBeNull();
  });

  test.each(["", "me", "@example.com", "me@"])("needs to be an email: %j", (email) => {
    expect(emailProblem(email)).toBe("Type your email.");
  });
});

describe("the emailed code", () => {
  test("is what was typed, without spaces in it", () => {
    expect(typedSignInCode(" 123 456 ")).toBe("123456");
  });

  test("is fine with 6 digits", () => {
    expect(signInCodeProblem("123456")).toBeNull();
  });

  test.each(["", "12345", "1234567", "12a456"])("needs 6 digits: %j", (code) => {
    expect(signInCodeProblem(code)).toBe("The emailed code is 6 digits.");
  });
});

describe("the display name", () => {
  test.each(["cr", "Crash Bandicoot", "a".repeat(32)])("is fine at 2 to 32 characters: %j", (name) => {
    expect(displayNameProblem(name)).toBeNull();
  });

  test.each(["", "c", "  c  ", "a".repeat(33)])("needs 2 to 32 characters: %j", (name) => {
    expect(displayNameProblem(name)).toBe("A name is 2 to 32 characters long.");
  });
});

describe("what the code step says", () => {
  test("says where the code went", () => {
    expect(codeSentText("me@example.com", false)).toBe("We emailed a code to me@example.com.");
  });

  test("says a new code was sent", () => {
    expect(codeSentText("me@example.com", true)).toBe("We emailed a new code to me@example.com.");
  });
});

describe("a display name's length", () => {
  test("is the one the level server's profiles table checks", () => {
    const migration = readFileSync(
      fileURLToPath(new URL("../../../../supabase/migrations/20261207120000_online_levels.sql", import.meta.url)),
      "utf8",
    );
    expect(migration).toContain(`between ${NAME_LENGTH.min} and ${NAME_LENGTH.max}`);
  });
});
