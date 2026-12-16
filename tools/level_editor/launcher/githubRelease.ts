// asking GitHub about one of c1x's releases
import { errorMessage } from "../src/errorMessage";
import type { Answer } from "../scripts/answer";
import { fetchWithTimeout, type Fetch } from "../scripts/fetch";

const RELEASES_API_URL = "https://api.github.com/repos/KallumP/c1x/releases";
const TIMEOUT_MS = 10000;
// GitHub's API refuses a request that doesn't say what's asking
const HEADERS = { Accept: "application/vnd.github+json", "User-Agent": "c1x-launcher" };

// GitHub's answer about the release at releasePath: "latest", or "tags/" and its tag
export async function askGitHubAboutRelease(
  releasePath: string,
  fetchUrl: Fetch,
): Promise<Answer<{ body: unknown }>> {
  try {
    const url = `${RELEASES_API_URL}/${releasePath}`;
    const init = { headers: HEADERS };
    const response = await fetchWithTimeout(fetchUrl, url, TIMEOUT_MS, init);
    if (!response.ok) {
      return { problem: `GitHub answered ${response.status}` };
    }
    return { body: await response.json() };
  } catch (error) {
    return { problem: `GitHub couldn't be reached (${errorMessage(error)})` };
  }
}
