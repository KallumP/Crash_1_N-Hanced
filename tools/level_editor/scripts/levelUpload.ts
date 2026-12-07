// uploading a level source to the level server as the signed-in player: a new
// level the first time, then a new version of that same level each time after
import { join } from "node:path";
import { includedLevels } from "../server/levels";
import { isBootableName } from "../server/settings";
import { removeLevelNote } from "../launcher/levelNote";
import { zipLevel } from "./levelZip";
import * as levelServer from "./levelServer";
import { isProblem, type Answer } from "./answer";
import type { Account, OwnLevel } from "./levelServer";

// the level server's calls the upload makes, or a test's stand-ins for them
export interface UploadCalls {
  findOwnLevel: typeof levelServer.findOwnLevel;
  addLevel: typeof levelServer.addLevel;
  addLevelVersion: typeof levelServer.addLevelVersion;
}

// what players see of a new level: its name and picture (null if there's none,
// which only a new version can do without, as it keeps its own)
export interface LevelDetails {
  name: string;
  logo: Uint8Array | null;
}

const NO_LOGO = { problem: "A level needs a picture the first time it's uploaded." };

export interface Uploaded {
  level: OwnLevel; // at the version just uploaded
  isNew: boolean;  // whether the level was added, rather than updated
}

// the player's level for level_src/<name>, adding one if they don't have it yet
async function findOrAddLevel(
  account: Account,
  name: string,
  details: LevelDetails,
  calls: UploadCalls,
): Promise<Answer<{ level: OwnLevel; isNew: boolean }>> {
  const own = await calls.findOwnLevel(account, name);
  if (isProblem(own)) {
    return own;
  }
  if (own) {
    return { level: own, isNew: false };
  }
  const { name: title, logo } = details;
  if (!logo) {
    return NO_LOGO;
  }
  const added = await calls.addLevel(account, { name: title, logo, folder: name });
  if (isProblem(added)) {
    return added;
  }
  return { level: added, isNew: true };
}

// why level_src/<name> can't be uploaded, or null if it can: a download is
// refused a folder the game can't boot
function folderNameProblem(name: string): { problem: string } | null {
  if (isBootableName(name)) {
    return null;
  }
  return {
    problem: `Rename the level's folder, ${name}, to only letters, digits, _ and - `
      + "first: otherwise players can't download it.",
  };
}

const INCLUDED_LEVEL = { problem: "This level comes with c1x, so it can't be uploaded." };

// why level_src/<name> can't be uploaded, in root, or null if it can
function uploadProblem(root: string, name: string): { problem: string } | null {
  if (includedLevels(root).includes(name)) {
    return INCLUDED_LEVEL;
  }
  return folderNameProblem(name);
}

// uploads level_src/<name>, signed in as the player, zipped as the next version
// of their level. a level downloaded and uploaded is the player's own from then
// on, so it's never offered the downloaded level's updates
export async function uploadLevel(
  account: Account,
  root: string,
  name: string,
  details: LevelDetails,
  calls: UploadCalls = levelServer,
): Promise<Answer<Uploaded>> {
  const problem = uploadProblem(root, name);
  if (problem) {
    return problem;
  }
  const found = await findOrAddLevel(account, name, details, calls);
  if (isProblem(found)) {
    return found;
  }
  const level = await calls.addLevelVersion(account, found.level, zipLevel(root, name));
  if (isProblem(level)) {
    return level;
  }
  removeLevelNote(join(root, name));
  return { level, isNew: found.isNew };
}
