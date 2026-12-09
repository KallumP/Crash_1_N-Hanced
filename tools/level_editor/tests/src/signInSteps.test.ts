import { describe, expect, test } from "vitest";
import { trySendCode, trySendCreatorName, trySendEmail, trySendRename } from "../../src/signIn";

// a stand-in for sending to the editor server: what it was sent, failing with
// refusal if there's one
function standInSend(refusal?: string) {
  const sent: string[] = [];
  const send = async (text: string) => {
    sent.push(text);
    if (refusal) {
      throw new Error(refusal);
    }
  };
  return { send, sent };
}

describe("sending the email to sign in with", () => {
  test("sends it without the spaces around it, with nothing wrong", async () => {
    const { send, sent } = standInSend();
    expect(await trySendEmail(" me@example.com ", send)).toBeNull();
    expect(sent).toEqual(["me@example.com"]);
  });

  test("sends nothing when it isn't an email, saying so", async () => {
    const { send, sent } = standInSend();
    expect(await trySendEmail("me", send)).toBe(
      "Type your email.",
    );
    expect(sent).toEqual([]);
  });

  test("is why the server refused it", async () => {
    const { send } = standInSend("Invalid email.");
    expect(await trySendEmail("me@example.com", send)).toBe("Invalid email.");
  });
});

describe("sending the emailed code", () => {
  test("sends it without spaces, with nothing wrong", async () => {
    const { send, sent } = standInSend();
    expect(await trySendCode(" 123 456 ", send)).toBeNull();
    expect(sent).toEqual(["123456"]);
  });

  test("sends nothing when it isn't a code, saying so", async () => {
    const { send, sent } = standInSend();
    expect(await trySendCode("12", send)).toBe("The emailed code is 6 digits.");
    expect(sent).toEqual([]);
  });

  test("is why the server refused it", async () => {
    const { send } = standInSend("Token has expired or is invalid");
    expect(await trySendCode("123456", send)).toBe("Token has expired or is invalid");
  });
});

describe("sending the creator name", () => {
  test("sends it without the spaces around it, with nothing wrong", async () => {
    const { send, sent } = standInSend();
    expect(await trySendCreatorName(" crash ", send)).toBeNull();
    expect(sent).toEqual(["crash"]);
  });

  test("sends nothing when it's too short, saying so", async () => {
    const { send, sent } = standInSend();
    expect(await trySendCreatorName("c", send)).toBe("A name is 2 to 32 characters long.");
    expect(sent).toEqual([]);
  });

  test("is why the server refused it", async () => {
    const { send } = standInSend("Someone already has that name: pick another.");
    expect(await trySendCreatorName("crash", send)).toBe(
      "Someone already has that name: pick another.",
    );
  });
});

describe("sending a new creator name", () => {
  test("sends it without the spaces around it, with nothing wrong", async () => {
    const { send, sent } = standInSend();
    expect(await trySendRename(" coco ", "crash", send)).toBeNull();
    expect(sent).toEqual(["coco"]);
  });

  test("sends nothing when it's the name the player has, saying so", async () => {
    const { send, sent } = standInSend();
    expect(await trySendRename(" crash ", "crash", send)).toBe("That's your name already.");
    expect(sent).toEqual([]);
  });

  test("sends nothing when it's too long, saying so", async () => {
    const { send, sent } = standInSend();
    expect(await trySendRename("c".repeat(33), "crash", send)).toBe("A name is 2 to 32 characters long.");
    expect(sent).toEqual([]);
  });

  test("is why the server refused it", async () => {
    const { send } = standInSend("Someone already has that name: pick another.");
    expect(await trySendRename("coco", "crash", send)).toBe("Someone already has that name: pick another.");
  });
});
