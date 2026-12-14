// c1x_tools list-online-levels [name]: the top levels players have shared, or
// those with name in theirs, one line each for the launcher's Levels tab to read

import { isProblem, type Answer } from "../scripts/answer";
import { listOnlineLevels, type OnlineLevel } from "../scripts/levelServer";

// what's said before each level's line, which the launcher looks for.
// online_levels.cpp has the same text, and a test checks the two are the same
export const ONLINE_LEVEL_PREFIX = "online level: ";

// text with its tabs and line ends made spaces, so it fits between a line's tabs
export const oneLine = (text: string) => text.replace(/[\t\r\n]/g, " ");

// the prefix, then the level's id, author, name, downloads and the day it was
// last updated, with tabs between
export function onlineLevelLine({ id, author, name, downloads, updated }: OnlineLevel): string {
  const fields = [id, oneLine(author), oneLine(name), downloads, updated];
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
  levels.forEach((level) => say(onlineLevelLine(level)));
  return 0;
}
