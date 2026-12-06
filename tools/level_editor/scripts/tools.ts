// c1x's tools for players, packed with node as build/c1x_tools.exe (toolsExe.ts)
// so they need nothing installed: the level build, the level editor, the
// launcher's check for a newer release, and the levels shared on mod.io
import { existsSync } from "node:fs";
import { join } from "node:path";
import { buildLevel, levelSourcePath } from "../builder/buildLevel";
import { repoFolders } from "../builder/repoFolders";
import { addressLine, startEditorServer } from "../server/editorServer";
import { downloadLevelCommand } from "../launcher/levelDownload";
import { downloadReleaseCommand } from "../launcher/releaseDownload";
import { downloadFile } from "../launcher/download";
import { fetchOnlineLevel } from "./modio";
import { forgetSignIn, nowInSeconds, signedInToken } from "./savedSignIn";
import { listOnlineLevelsCommand } from "../launcher/onlineLevels";
import { checkLevelUpdatesCommand } from "../launcher/levelUpdates";
import { checkUpdate } from "../launcher/updateCheck";
import { emailSignInCodeCommand, signInWithCodeCommand } from "../launcher/signIn";

export type ToolsCommand =
  | { kind: "build-level"; level: string }
  | { kind: "editor" }
  | { kind: "check-update"; version: string }
  | { kind: "list-online-levels"; name: string }
  | { kind: "check-level-updates" }
  | { kind: "download-level"; modId: number }
  | { kind: "download-release"; version: string }
  | { kind: "sign-in-email"; email: string }
  | { kind: "sign-in-code"; code: string }
  | { kind: "usage" };

export const USAGE = `usage: c1x_tools build-level <level>
       c1x_tools editor
       c1x_tools check-update <version>
       c1x_tools list-online-levels [name]
       c1x_tools check-level-updates
       c1x_tools download-level <id>
       c1x_tools download-release <version>
       c1x_tools sign-in-email <email>
       c1x_tools sign-in-code <code>
       (from tools/level_editor: npm run build-level -- <level>, npm run editor)

  build-level  builds a level source into build/levels: its name, such as
               1_tide_ruins (its folder in level_src), or the path of a level
               source's folder or .obj; its level.cfg and objects.json, which
               the level editor sets, scale, turn and place things in it
  editor       starts the level editor (its page built into build/editor by
               make, or npm run build), and says where it is
  check-update asks GitHub for c1x's latest release, and says if it's newer
               than version (two numbers, like 1.3), or why it can't tell
  list-online-levels
               lists the 10 most downloaded levels shared on mod.io, or those
               with name in theirs, one a line: its id, author and name
  check-level-updates
               lists the levels in level_src downloaded from mod.io that have
               a newer file there, one a line: its folder and id
  download-level
               downloads the level with that id from mod.io into level_src,
               then builds it
  download-release
               downloads that release of c1x (two numbers, like 1.5), unzips
               it beside this c1x's folder with the player's things copied in,
               and says where
  sign-in-email
               has mod.io email a sign-in code to email, for downloading levels
               signed in
  sign-in-code signs in to mod.io with the code that was emailed, keeping the
               sign-in in modio_token.json`;

const MOD_ID = /^[1-9]\d*$/; // a mod's id on mod.io
const EDITOR_PORT = 5173; // vite's, as npm run dev has it

// builds a level; whether it did
function runBuildLevel(repo: string, level: string): boolean {
  const { sourcesDir, streamsDir, levelsDir } = repoFolders(repo);
  return buildLevel(levelSourcePath(level, sourcesDir), { streamsDir, levelsDir, log: console.log });
}

// downloads a level from mod.io into level_src and builds it; its exit code
function runDownloadLevel(repo: string, modId: number): Promise<number> {
  const calls = {
    fetchOnlineLevel,
    downloadFile,
    signedInToken: () => signedInToken(repo, nowInSeconds()),
    forgetSignIn: () => forgetSignIn(repo),
    buildLevel: (name: string) => runBuildLevel(repo, name),
  };
  return downloadLevelCommand(repoFolders(repo).sourcesDir, modId, console.log, calls);
}

// starts the editor, which runs until the process is stopped; whether it started
async function runEditor(repo: string): Promise<boolean> {
  const { editorPageDir } = repoFolders(repo);
  if (!existsSync(join(editorPageDir, "index.html"))) {
    console.log(`the level editor's page isn't built in ${editorPageDir}: run make (or npm run build in tools/level_editor)`);
    return false;
  }
  const { address } = await startEditorServer({ repo, pageDir: editorPageDir, firstPort: EDITOR_PORT });
  console.log("c1x level editor");
  console.log(addressLine(address));
  return true;
}

// what each command does: whether it worked, or its exit code
export type ToolsHandlers = {
  buildLevel: (level: string) => boolean;
  editor: () => Promise<boolean>;
  checkUpdate: (version: string) => Promise<number>;
  listOnlineLevels: (name: string) => Promise<number>;
  checkLevelUpdates: () => Promise<number>;
  downloadLevel: (modId: number) => Promise<number>;
  downloadRelease: (version: string) => Promise<number>;
  signInEmail: (email: string) => Promise<number>;
  signInCode: (code: string) => Promise<number>;
};

// the commands, run in the project's folder repo
export function toolsHandlers(repo: string): ToolsHandlers {
  return {
    buildLevel: (level) => runBuildLevel(repo, level),
    editor: () => runEditor(repo),
    checkUpdate: (version) => checkUpdate(version, console.log),
    listOnlineLevels: (name) => listOnlineLevelsCommand(name, console.log),
    checkLevelUpdates: () =>
      checkLevelUpdatesCommand(repoFolders(repo).sourcesDir, console.log),
    downloadLevel: (modId) => runDownloadLevel(repo, modId),
    downloadRelease: (version) => downloadReleaseCommand(repo, version, console.log),
    signInEmail: (email) => emailSignInCodeCommand(email, console.log),
    signInCode: (code) => signInWithCodeCommand(repo, code, console.log),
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
  if (!MOD_ID.test(id)) {
    return null;
  }
  return { kind: "download-level", modId: Number(id) };
}

const COMMANDS = new Map<string, CommandEntry>([
  ["build-level", entry(
    oneArgument((level) => ({ kind: "build-level", level })),
    ({ level }, handlers) => Number(!handlers.buildLevel(level)),
  )],
  ["editor", entry(
    noArguments({ kind: "editor" }),
    async (_command, handlers) => Number(!(await handlers.editor())),
  )],
  ["check-update", entry(
    oneArgument((version) => ({ kind: "check-update", version })),
    ({ version }, handlers) => handlers.checkUpdate(version),
  )],
  ["list-online-levels", entry(
    (args) => ({ kind: "list-online-levels", name: args.join(" ") }),
    ({ name }, handlers) => handlers.listOnlineLevels(name),
  )],
  ["check-level-updates", entry(
    noArguments({ kind: "check-level-updates" }),
    (_command, handlers) => handlers.checkLevelUpdates(),
  )],
  ["download-level", entry(
    oneArgument(downloadLevelOf),
    ({ modId }, handlers) => handlers.downloadLevel(modId),
  )],
  ["download-release", entry(
    oneArgument((version) => ({ kind: "download-release", version })),
    ({ version }, handlers) => handlers.downloadRelease(version),
  )],
  ["sign-in-email", entry(
    oneArgument((email) => ({ kind: "sign-in-email", email })),
    ({ email }, handlers) => handlers.signInEmail(email),
  )],
  ["sign-in-code", entry(
    oneArgument((code) => ({ kind: "sign-in-code", code })),
    ({ code }, handlers) => handlers.signInCode(code),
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
