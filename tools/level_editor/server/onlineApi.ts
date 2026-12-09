// the level editor's online levels api, for sharing a level from the editor.
// paths are after /api/online:
//   GET  /account               whether the player is signed in, and their display
//                               name, null until they pick one ({ signedIn, creatorName })
//   POST /email                 has the level server email the player a code ({ email })
//   POST /code                  signs in with it ({ email, code }), keeping the sign-in
//                               in online_sign_in.json
//   POST /creator-name          sets the player's creator name ({ name })
//   POST /sign-out              forgets the sign-in
//   GET  /levels/<name>         the player's level for it, if they have one ({ online })
//   POST /levels/<name>/upload  uploads it, as an Uploaded
import { join } from "node:path";
import { levelOptions } from "../builder/levelCfg";
import { repoFolders } from "../builder/repoFolders";
import { uploadLevel } from "../scripts/levelUpload";
import { isProblem, type Answer } from "../scripts/answer";
import {
  creatorName,
  findOwnLevel,
  isUploaded,
  setCreatorName,
  type Account,
} from "../scripts/levelServer";
import { emailSignInCode, refreshSignIn, signInWithCode } from "../scripts/supabase";
import {
  currentSignIn,
  forgetSignIn,
  nowInSeconds,
  saveSignIn,
} from "../scripts/playerSignIn";
import { json, NOT_FOUND, refused, type ApiResponse, type ReadBody } from "./api";
import { hasLevelSource } from "./levels";
import { errorMessage } from "../src/errorMessage";

// the level server's calls and the clock, or a test's stand-ins for them
export interface OnlineCalls {
  emailSignInCode: typeof emailSignInCode;
  signInWithCode: typeof signInWithCode;
  refreshSignIn: typeof refreshSignIn;
  creatorName: typeof creatorName;
  setCreatorName: typeof setCreatorName;
  findOwnLevel: typeof findOwnLevel;
  uploadLevel: typeof uploadLevel;
  now: () => number; // seconds since 1970
}

const ONLINE_CALLS: OnlineCalls = {
  emailSignInCode,
  signInWithCode,
  refreshSignIn,
  creatorName,
  setCreatorName,
  findOwnLevel,
  uploadLevel,
  now: nowInSeconds,
};

const NOT_SIGNED_IN: ApiResponse = {
  status: 401,
  type: "text/plain",
  body: "Sign in first.",
};

const SIGNED_OUT_ACCOUNT = { signedIn: false, creatorName: null };

// the level server's answer as json, or a 400 saying why it refused
function answered<T>(
  answer: Answer<T>,
  toBody: (value: T) => unknown = (value) => value,
): ApiResponse {
  if (isProblem(answer)) {
    return refused(answer.problem);
  }
  return json(toBody(answer));
}

// whether the level server refused the player's token, forgetting it if so
function forgotRefusedSignIn<T>(repo: string, answer: Answer<T>): boolean {
  if (isProblem(answer) && answer.signedOut) {
    forgetSignIn(repo);
    return true;
  }
  return false;
}

// the level server's answer to a request signed in as the player, as answered
// gives it, or signed out, the sign-in forgotten, when it refused their token
function answeredSignedIn<T>(
  repo: string,
  answer: Answer<T>,
  toBody?: (value: T) => unknown,
): ApiResponse {
  if (forgotRefusedSignIn(repo, answer)) {
    return NOT_SIGNED_IN;
  }
  return answered(answer, toBody);
}

// the player's account to sign requests in with, or the response when there's none
async function signedInAccount(repo: string, calls: OnlineCalls): Promise<Account | ApiResponse> {
  const signIn = await currentSignIn(repo, calls.now(), calls.refreshSignIn);
  if (isProblem(signIn)) {
    return refused(signIn.problem);
  }
  return signIn ?? NOT_SIGNED_IN;
}

const isAccount = (account: Account | ApiResponse): account is Account => "token" in account;

// the request body's text fields, refusing the request (by throwing) without them
async function bodyFields<F extends string>(readBody: ReadBody, ...fields: F[]): Promise<Record<F, string>> {
  const body = JSON.parse(await readBody()) as Record<string, unknown>;
  for (const field of fields) {
    if (typeof body[field] !== "string") {
      throw new Error(`The request has no ${field}.`);
    }
  }
  return body as Record<F, string>;
}

async function accountStatus(repo: string, calls: OnlineCalls): Promise<ApiResponse> {
  const account = await signedInAccount(repo, calls);
  if (account === NOT_SIGNED_IN) {
    return json(SIGNED_OUT_ACCOUNT);
  }
  if (!isAccount(account)) {
    return account;
  }
  const name = await calls.creatorName(account);
  if (forgotRefusedSignIn(repo, name)) {
    return json(SIGNED_OUT_ACCOUNT);
  }
  return answered(name, (saved) => ({ signedIn: true, creatorName: saved }));
}

async function signInWithEmailedCode(
  repo: string,
  readBody: ReadBody,
  calls: OnlineCalls,
): Promise<ApiResponse> {
  const { email, code } = await bodyFields(readBody, "email", "code");
  const signIn = await calls.signInWithCode(email, code);
  if (isProblem(signIn)) {
    return refused(signIn.problem);
  }
  saveSignIn(repo, signIn);
  return json({ signedIn: true });
}

async function saveCreatorName(
  repo: string,
  readBody: ReadBody,
  calls: OnlineCalls,
): Promise<ApiResponse> {
  const account = await signedInAccount(repo, calls);
  if (!isAccount(account)) {
    return account;
  }
  const name = (await bodyFields(readBody, "name")).name.trim();
  const set = await calls.setCreatorName(account, name);
  return answeredSignedIn(repo, set, () => ({ creatorName: name }));
}

async function accountResponse(
  repo: string,
  method: string,
  step: string,
  readBody: ReadBody,
  calls: OnlineCalls,
): Promise<ApiResponse> {
  if (method === "GET" && step === "account") {
    return accountStatus(repo, calls);
  }
  if (method === "POST" && step === "email") {
    const { email } = await bodyFields(readBody, "email");
    return answered(await calls.emailSignInCode(email));
  }
  if (method === "POST" && step === "code") {
    return signInWithEmailedCode(repo, readBody, calls);
  }
  if (method === "POST" && step === "creator-name") {
    return saveCreatorName(repo, readBody, calls);
  }
  if (method === "POST" && step === "sign-out") {
    forgetSignIn(repo);
    return json({});
  }
  return NOT_FOUND;
}

// titled as its level.cfg does
async function uploadOwnLevel(
  repo: string,
  name: string,
  account: Account,
  calls: OnlineCalls,
): Promise<ApiResponse> {
  const root = repoFolders(repo).sourcesDir;
  const details = { name: levelOptions(join(root, name)).title };
  return answeredSignedIn(repo, await calls.uploadLevel(account, root, name, details));
}

async function levelResponse(
  repo: string,
  method: string,
  parts: string[],
  calls: OnlineCalls,
): Promise<ApiResponse> {
  const [name, action] = parts;
  if (!hasLevelSource(repoFolders(repo).sourcesDir, name)) {
    return NOT_FOUND;
  }
  const account = await signedInAccount(repo, calls);
  if (!isAccount(account)) {
    return account;
  }
  if (method === "GET" && parts.length === 1) {
    const own = await calls.findOwnLevel(account, name);
    return answeredSignedIn(repo, own, (level) => ({ online: level && isUploaded(level) ? level : null }));
  }
  if (method === "POST" && action === "upload" && parts.length === 2) {
    return uploadOwnLevel(repo, name, account, calls);
  }
  return NOT_FOUND;
}

// answers a request to the online levels api in repo: its method, its path after
// /api/online, and its body when it's needed. a request that fails is a 400 saying
// why, one for a path it doesn't have a 404, and one needing a sign-in without one a 401
export async function onlineApi(
  repo: string,
  method: string,
  path: string,
  readBody: ReadBody,
  calls: OnlineCalls = ONLINE_CALLS,
): Promise<ApiResponse> {
  try {
    const parts = decodeURIComponent(path.split("?")[0]).split("/").filter(Boolean);
    if (parts[0] === "levels") {
      return await levelResponse(repo, method, parts.slice(1), calls);
    }
    if (parts.length === 1) {
      return await accountResponse(repo, method, parts[0], readBody, calls);
    }
    return NOT_FOUND;
  } catch (error) {
    return refused(errorMessage(error));
  }
}
