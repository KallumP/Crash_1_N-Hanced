import { join } from "node:path";
import { includedLevels } from "../server/levels";
import { uploadableLevelVersion } from "../server/levelVersion";
import { isBootableName } from "../server/settings";
import { removeLevelNote } from "../launcher/levelNote";
import { LEVEL_UNZIPPED_MAX } from "../launcher/levelUnzip";
import { unzippedSize } from "../launcher/zipEntries";
import { zipLevel } from "./levelZip";
import * as levelServer from "./levelServer";
import { isProblem, type Answer } from "./answer";
import type { Account, OwnLevel } from "./levelServer";

export interface UploadCalls {
  findOwnLevel: typeof levelServer.findOwnLevel;
  addLevel: typeof levelServer.addLevel;
  addLevelVersion: typeof levelServer.addLevelVersion;
}

export interface Uploaded {
  level: OwnLevel; // at the version just uploaded
  isNew: boolean;  // whether the level was added, rather than updated
}

async function findOrAddLevel(
  account: Account,
  name: string,
  title: string,
  calls: UploadCalls,
): Promise<Answer<Uploaded>> {
  const own = await calls.findOwnLevel(account, name);
  if (isProblem(own)) {
    return own;
  }
  if (own) {
    return { level: own, isNew: !levelServer.isUploaded(own) };
  }
  const added = await calls.addLevel(account, { name: title, folder: name });
  if (isProblem(added)) {
    return added;
  }
  return { level: added, isNew: true };
}

// a download is refused a folder the game can't boot
function folderNameProblem(name: string): { problem: string } | null {
  if (isBootableName(name)) {
    return null;
  }
  return {
    problem: `Rename the level's folder, ${name}, to only letters, digits, _ and - `
      + "first: otherwise players can't download it.",
  };
}

const INCLUDED_LEVEL = { problem: "This level comes with Crash 1 N-Hanced, so it can't be uploaded." };

function uploadProblem(root: string, name: string): { problem: string } | null {
  if (includedLevels(root).includes(name)) {
    return INCLUDED_LEVEL;
  }
  return folderNameProblem(name);
}

// a level no player could download is never uploaded
function sizeProblem(zip: Uint8Array, unzippedMax: number): { problem: string } | null {
  if ((unzippedSize(zip) ?? 0) <= unzippedMax) {
    return null;
  }
  const mb = unzippedMax / 1024 / 1024;
  return { problem: `The level is more than ${mb} MB once unzipped, too big to share.` };
}

// once uploaded, a downloaded level is the player's own: its note goes, so it's
// never offered the downloaded level's updates
export async function uploadLevel(
  account: Account,
  root: string,
  name: string,
  title: string,
  calls: UploadCalls = levelServer,
  unzippedMax = LEVEL_UNZIPPED_MAX,
): Promise<Answer<Uploaded>> {
  const problem = uploadProblem(root, name);
  if (problem) {
    return problem;
  }
  const zip = zipLevel(root, name);
  const tooBig = sizeProblem(zip, unzippedMax);
  if (tooBig) {
    return tooBig;
  }
  const found = await findOrAddLevel(account, name, title, calls);
  if (isProblem(found)) {
    return found;
  }
  const c1xVersion = uploadableLevelVersion(root, name);
  const level = await calls.addLevelVersion(account, found.level, { title, c1xVersion, zip });
  if (isProblem(level)) {
    return level;
  }
  removeLevelNote(join(root, name));
  return { level, isNew: found.isNew };
}
