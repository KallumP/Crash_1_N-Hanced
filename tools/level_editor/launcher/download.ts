// downloading a file whole, for a level from mod.io and a release from GitHub
import { errorMessage } from "../src/errorMessage";
import type { Answer } from "../scripts/answer";
import { fetchWithTimeout, type Fetch } from "../scripts/fetch";

// long enough for a release's zip on a slow connection; a request still has to
// give up some time, rather than leave the launcher saying it's downloading
const DOWNLOAD_TIMEOUT_MS = 10 * 60 * 1000;

export async function downloadFile(
  url: string,
  headers: Record<string, string> = {},
  fetchUrl: Fetch = fetch,
): Promise<Answer<Uint8Array>> {
  try {
    const init = { headers };
    const response = await fetchWithTimeout(fetchUrl, url, DOWNLOAD_TIMEOUT_MS, init);
    if (!response.ok) {
      const { status } = response;
      return { problem: `the download answered ${status}`, status };
    }
    return new Uint8Array(await response.arrayBuffer());
  } catch (error) {
    return { problem: `the download failed (${errorMessage(error)})` };
  }
}
