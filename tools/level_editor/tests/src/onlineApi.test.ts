import { describe, expect, test } from "vitest";
import {
  fetchOwnLevel,
  isSignedOutError,
  submitDisplayName,
  submitSignInCode,
  uploadLevel,
} from "../../src/onlineApi";

// a stand-in for fetch, the editor server answering every request with status and text
const serverAnswering = (status: number, text: string) =>
  async () => new Response(text, { status });

// what a request to the editor server threw
async function thrownBy(request: Promise<unknown>): Promise<unknown> {
  try {
    await request;
  } catch (error) {
    return error;
  }
  return null;
}

describe("a request the editor server refuses", () => {
  test("throws its text", async () => {
    const fetchUrl = serverAnswering(400, "JWT expired");
    await expect(fetchOwnLevel("1_tide_ruins", fetchUrl)).rejects.toThrow("JWT expired");
  });

  test("signs the player out when it's a 401", async () => {
    const fetchUrl = serverAnswering(401, "Sign in first.");
    const thrown = await thrownBy(fetchOwnLevel("1_tide_ruins", fetchUrl));
    expect(isSignedOutError(thrown)).toBe(true);
  });

  test("doesn't sign the player out when it's anything else", async () => {
    const fetchUrl = serverAnswering(400, "Validation failed.");
    const thrown = await thrownBy(fetchOwnLevel("1_tide_ruins", fetchUrl));
    expect(isSignedOutError(thrown)).toBe(false);
  });

  test("doesn't sign the player out when the server can't be reached", () => {
    expect(isSignedOutError(new TypeError("Failed to fetch"))).toBe(false);
  });
});

// a stand-in for fetch answering every request with answer, and the requests it was sent
function serverAnswerWith(answer: unknown) {
  const requests: { url: string; init?: RequestInit }[] = [];
  const fetchUrl = async (url: string, init?: RequestInit) => {
    requests.push({ url, init });
    return Response.json(answer);
  };
  return { fetchUrl, requests };
}

describe("signing in through the editor server", () => {
  test("sends the code with the email it went to", async () => {
    const { fetchUrl, requests } = serverAnswerWith({ signedIn: true });
    await submitSignInCode("me@example.com", "123456", fetchUrl);
    expect(requests[0].url).toBe("/api/online/code");
    expect(JSON.parse(String(requests[0].init?.body))).toEqual({
      email: "me@example.com",
      code: "123456",
    });
  });

  test("sends the display name the player picked", async () => {
    const { fetchUrl, requests } = serverAnswerWith({ displayName: "crash" });
    await submitDisplayName("crash", fetchUrl);
    expect(requests[0].url).toBe("/api/online/display-name");
    expect(JSON.parse(String(requests[0].init?.body))).toEqual({ name: "crash" });
  });
});

describe("uploading a level through the editor server", () => {
  const serverUploading = () =>
    serverAnswerWith({ level: { id: 7, folder: "1_tide_ruins", version: 1 }, isNew: true });

  test("posts to the level's upload path", async () => {
    const { fetchUrl, requests } = serverUploading();
    await uploadLevel("1_tide_ruins", "AQID", fetchUrl);
    expect(requests[0].url).toBe("/api/online/levels/1_tide_ruins/upload");
    expect(requests[0].init?.method).toBe("POST");
  });

  test("sends only its picture", async () => {
    const { fetchUrl, requests } = serverUploading();
    await uploadLevel("1_tide_ruins", "AQID", fetchUrl);
    expect(JSON.parse(String(requests[0].init?.body))).toEqual({ logo: "AQID" });
  });
});
