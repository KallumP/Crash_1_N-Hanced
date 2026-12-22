// c1x's tools for players, packed with node as build/c1x_tools.exe (toolsExe.ts)
// so they need nothing installed: the level build, the level editor, the
// launcher's check for a newer release and its announcements, and the levels
// players share online
import { existsSync } from "node:fs";
import { join } from "node:path";
import { buildLevel, levelSourcePath } from "../builder/buildLevel";
import { repoFolders } from "../builder/repoFolders";
import { addressLine, startEditorServer } from "../server/editorServer";
import { setEditorVersion } from "../server/editorVersion";
import { downloadLevelCommand, type DownloadCalls } from "../launcher/levelDownload";
import { downloadReleaseCommand } from "../launcher/releaseDownload";
import { downloadFile } from "../launcher/download";
import { countDownload, fetchOnlineLevel, listOnlineLevels } from "./levelServer";
import { savedUserId } from "./playerSignIn";
import { listOnlineLevelsCommand } from "../launcher/onlineLevels";
import { listAnnouncementsCommand } from "../launcher/announcements";
import { checkLevelUpdatesCommand } from "../launcher/levelUpdates";
import { checkUpdate } from "../launcher/updateCheck";
import { DEV_BUILD_VERSION, isReleaseVersion } from "./releaseVersion";

export type ToolsCommand =
  | { kind: "build-level"; level: string }
  | { kind: "editor"; version: string }
  | { kind: "check-update"; version: string }
  | { kind: "list-online-levels"; name: string }
  | { kind: "list-announcements" }
  | { kind: "check-level-updates" }
  | { kind: "download-level"; levelId: number }
  | { kind: "download-release"; version: string }
  | { kind: "usage" };

export const USAGE = `usage: c1x_tools build-level <level>
       c1x_tools editor [version]
       c1x_tools check-update <version>
       c1x_tools list-online-levels [name]
       c1x_tools list-announcements
       c1x_tools check-level-updates
       c1x_tools download-level <id>
       c1x_tools download-release <version>
       (from tools/level_editor: npm run build-level -- <level>, npm run editor)

  build-level  builds a level source into build/levels: its name, such as
               1_tide_ruins (its folder in level_src), or the path of a level
               source's folder or .obj; its level.cfg and objects.json, which
               the level editor sets, scale, turn and place things in it
  editor       starts the level editor (its page built into build/editor by
               make, or npm run build), and says where it is; version is the
               release it saves levels as made on (two numbers, like 1.9), a
               dev build's without one
  check-update asks GitHub for c1x's latest release, and says if it's newer
               than version (two numbers, like 1.3), or why it can't tell
  list-online-levels
               lists the 10 most downloaded levels shared online, or those
               with name in theirs, one a line: its id, author, name,
               downloads and the day it was last updated, then its folder
               if the signed-in player uploaded it
  list-announcements
               lists the newest announcements, one a line: its id, the day
               it went up and its message
  check-level-updates
               lists the downloaded levels in level_src that have a newer
               version online, one a line: its folder and id
  download-level
               downloads the online level with that id into level_src,
               then builds it; one the signed-in player uploaded comes
               back as their own
  download-release
               downloads that release of c1x (two numbers, like 1.5), unzips
               it beside this c1x's folder with the player's things copied in,
               and says where`;

const LEVEL_ID = /^[1-9]\d*$/; // an online level's id
const EDITOR_PORT = 5173; // vite's, as npm run dev has it

// builds a level; whether it did
function runBuildLevel(repo: string, level: string): boolean {
  const { sourcesDir, streamsDir, levelsDir } = repoFolders(repo);
  return buildLevel(levelSourcePath(level, sourcesDir), { streamsDir, levelsDir, log: console.log });
}

// what the online commands ask of the level server and the build, which a test stands in for
export type OnlineCalls = DownloadCalls & { listOnlineLevels: typeof listOnlineLevels };

function onlineCalls(repo: string, standIns: Partial<OnlineCalls>): OnlineCalls {
  return {
    listOnlineLevels,
    fetchOnlineLevel,
    downloadFile,
    countDownload,
    buildLevel: (name: string) => runBuildLevel(repo, name),
    ...standIns,
  };
}

// downloads an online level into level_src and builds it; its exit code
function runDownloadLevel(repo: string, levelId: number, calls: OnlineCalls): Promise<number> {
  return downloadLevelCommand(repoFolders(repo).sourcesDir, levelId, savedUserId(repo), console.log, calls);
}

// starts the editor, which runs until the process is stopped; whether it started
async function runEditor(repo: string, version: string): Promise<boolean> {
  const { editorPageDir } = repoFolders(repo);
  if (!existsSync(join(editorPageDir, "index.html"))) {
    console.log(`the level editor's page isn't built in ${editorPageDir}: run make (or npm run build in tools/level_editor)`);
    return false;
  }
  setEditorVersion(version);
  const { address } = await startEditorServer({ repo, pageDir: editorPageDir, firstPort: EDITOR_PORT });
  console.log("Crash 1 N-Hanced level editor");
  console.log(addressLine(address));
  return true;
}

// what each command does: whether it worked, or its exit code
export type ToolsHandlers = {
  buildLevel: (level: string) => boolean;
  editor: (version: string) => Promise<boolean>;
  checkUpdate: (version: string) => Promise<number>;
  listOnlineLevels: (name: string) => Promise<number>;
  listAnnouncements: () => Promise<number>;
  checkLevelUpdates: () => Promise<number>;
  downloadLevel: (levelId: number) => Promise<number>;
  downloadRelease: (version: string) => Promise<number>;
};

// the commands, run in the project's folder repo
export function toolsHandlers(repo: string, standIns: Partial<OnlineCalls> = {}): ToolsHandlers {
  const calls = onlineCalls(repo, standIns);
  return {
    buildLevel: (level) => runBuildLevel(repo, level),
    editor: (version) => runEditor(repo, version),
    checkUpdate: (version) => checkUpdate(version, console.log),
    listOnlineLevels: (name) =>
      listOnlineLevelsCommand(name, savedUserId(repo), console.log, calls.listOnlineLevels),
    listAnnouncements: () => listAnnouncementsCommand(console.log),
    checkLevelUpdates: () =>
      checkLevelUpdatesCommand(repoFolders(repo).sourcesDir, console.log),
    downloadLevel: (levelId) => runDownloadLevel(repo, levelId, calls),
    downloadRelease: (version) => downloadReleaseCommand(repo, version, console.log),
  };
}

type ExitCode = number | Promise<number>;

interface CommandEntry {
  parse: (args: string[]) => ToolsCommand | null;
  // runs what args ask for with handlers, or nothing if they don't ask for the command
  run: (args: string[], handlers: ToolsHandlers) => ExitCode | undefined;
}

// a command: how its arguments are read, and what's run for it once they are
function entry<C extends ToolsCommand>(
  parse: (args: string[]) => C | null,
  runCommand: (command: C, handlers: ToolsHandlers) => ExitCode,
): CommandEntry {
  const run = (args: string[], handlers: ToolsHandlers) => {
    const command = parse(args);
    if (!command) {
      return undefined;
    }
    return runCommand(command, handlers);
  };
  return { parse, run };
}

function noArguments<C extends ToolsCommand>(command: C) {
  return (args: string[]): C | null => {
    if (args.length !== 0) {
      return null;
    }
    return command;
  };
}

function oneArgument<C extends ToolsCommand>(toCommand: (argument: string) => C | null) {
  return (args: string[]): C | null => {
    if (args.length !== 1) {
      return null;
    }
    return toCommand(args[0]);
  };
}

function downloadLevelOf(id: string): ToolsCommand & { kind: "download-level" } | null {
  if (!LEVEL_ID.test(id)) {
    return null;
  }
  return { kind: "download-level", levelId: Number(id) };
}

// a dev build's launcher runs the editor without a version
function editorOf(args: string[]): ToolsCommand & { kind: "editor" } | null {
  if (args.length === 0) {
    return { kind: "editor", version: DEV_BUILD_VERSION };
  }
  if (args.length !== 1 || !isReleaseVersion(args[0])) {
    return null;
  }
  return { kind: "editor", version: args[0] };
}

const COMMANDS = new Map<string, CommandEntry>([
  ["build-level", entry(
    oneArgument((level) => ({ kind: "build-level", level })),
    ({ level }, handlers) => Number(!handlers.buildLevel(level)),
  )],
  ["editor", entry(
    editorOf,
    async ({ version }, handlers) => Number(!(await handlers.editor(version))),
  )],
  ["check-update", entry(
    oneArgument((version) => ({ kind: "check-update", version })),
    ({ version }, handlers) => handlers.checkUpdate(version),
  )],
  ["list-online-levels", entry(
    (args) => ({ kind: "list-online-levels", name: args.join(" ") }),
    ({ name }, handlers) => handlers.listOnlineLevels(name),
  )],
  ["list-announcements", entry(
    noArguments({ kind: "list-announcements" }),
    (_command, handlers) => handlers.listAnnouncements(),
  )],
  ["check-level-updates", entry(
    noArguments({ kind: "check-level-updates" }),
    (_command, handlers) => handlers.checkLevelUpdates(),
  )],
  ["download-level", entry(
    oneArgument(downloadLevelOf),
    ({ levelId }, handlers) => handlers.downloadLevel(levelId),
  )],
  ["download-release", entry(
    oneArgument((version) => ({ kind: "download-release", version })),
    ({ version }, handlers) => handlers.downloadRelease(version),
  )],
]);

// what the command line asks for
export function toolsCommand(args: string[]): ToolsCommand {
  const [name, ...rest] = args;
  return COMMANDS.get(name)?.parse(rest) ?? { kind: "usage" };
}

// runs what the command line asks for with handlers; its exit code
export async function runTools(args: string[], handlers: ToolsHandlers): Promise<number> {
  const [name, ...rest] = args;
  const exitCode = await COMMANDS.get(name)?.run(rest, handlers);
  if (exitCode === undefined) {
    console.log(USAGE);
    return 1;
  }
  return exitCode;
}
