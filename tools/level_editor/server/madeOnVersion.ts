// the c1x version a level was last saved on in the editor, which the launcher shows.
// it's a file of its own, not a level.cfg setting, as builds before v1.9 refuse a
// level.cfg setting they don't know; they read only the .json files they know by name
import { writeFileSync } from "node:fs";
import { join } from "node:path";
import { levelFolder } from "./levels";

export const MADE_ON_VERSION_FILE = "c1x_version.json";

export function writeMadeOnVersion(root: string, name: string, version: string): void {
  const path = join(levelFolder(root, name), MADE_ON_VERSION_FILE);
  writeFileSync(path, `${JSON.stringify({ version })}\n`);
}
