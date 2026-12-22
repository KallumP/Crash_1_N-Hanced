// c1x_tools list-online-levels [name]: the top levels players have shared, or
// those with name in theirs, one line each for the launcher's Levels tab to read

import { isProblem, type Answer } from "../scripts/answer";
import { isOwnedBy, listOnlineLevels, type OnlineLevel } from "../scripts/levelServer";
import { oneLine } from "./toolLine";

// what's said before each level's line, which the launcher looks for.
// online_levels.cpp has the same text, and a test checks the two are the same
export const ONLINE_LEVEL_PREFIX = "online level: ";

// the prefix, then the level's id, author, name, downloads, the day it was last
// updated and its c1x version ("" for none), then its folder if userId uploaded
// it, with tabs between
export function onlineLevelLine(level: OnlineLevel, userId: string | null): string {
  const { id, author, name, folder, downloads, updated, c1xVersion } = level;
  const fields = [id, oneLine(author), oneLine(name), downloads, updated, c1xVersion ?? ""];
  if (isOwnedBy(level, userId)) {
    fields.push(folder);
  }
  return `${ONLINE_LEVEL_PREFIX}${fields.join("\t")}`;
}

function noLevelsLine(name: string): string {
  if (!name) {
    return "no levels are online yet";
  }
  return `no online levels have "${name}" in their name`;
}

// says the line of each top online level, or each with name in theirs, or that
// there are none, or why it can't tell; returns the exit code, 1 when it can't
// tell. list is a test's stand-in
export async function listOnlineLevelsCommand(
  name: string,
  userId: string | null,
  say: (line: string) => void,
  list: (name: string) => Promise<Answer<OnlineLevel[]>> = listOnlineLevels,
): Promise<number> {
  const levels = await list(name);
  if (isProblem(levels)) {
    say(`couldn't list the online levels: ${levels.problem}`);
    return 1;
  }
  if (levels.length === 0) {
    say(noLevelsLine(name));
  }
  levels.forEach((level) => say(onlineLevelLine(level, userId)));
  return 0;
}
