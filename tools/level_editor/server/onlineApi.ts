import type { ApiResponse, ReadBody } from "./api";
import type { Answer } from "../scripts/answer";
import type { Account, OwnLevel } from "../scripts/levelServer";
import type { LevelDetails, Uploaded } from "../scripts/levelUpload";
import type { SignIn } from "../scripts/supabase";

export interface OnlineCalls {
  emailSignInCode: (email: string) => Promise<Answer<object>>;
  signInWithCode: (email: string, code: string) => Promise<Answer<SignIn>>;
  refreshSignIn: (refreshToken: string) => Promise<Answer<SignIn>>;
  displayName: (account: Account) => Promise<Answer<string | null>>;
  setDisplayName: (account: Account, name: string) => Promise<Answer<object>>;
  findOwnLevel: (account: Account, folder: string) => Promise<Answer<OwnLevel | null>>;
  uploadLevel: (account: Account, root: string, name: string, details: LevelDetails) => Promise<Answer<Uploaded>>;
  now: () => number;
}

export async function onlineApi(
  _repo: string,
  _method: string,
  _path: string,
  _readBody: ReadBody,
  _calls?: OnlineCalls,
): Promise<ApiResponse> {
  return { status: 500, type: "text/plain", body: "todo" };
}
