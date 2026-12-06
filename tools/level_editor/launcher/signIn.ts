// c1x_tools sign-in-email <email> and sign-in-code <code>: signing in to mod.io
// from the launcher's Online levels, for a player to download levels while the
// game isn't live
import { isProblem } from "../scripts/answer";
import { emailSignInCode, signInWithCode } from "../scripts/modio";
import { saveSignIn } from "../scripts/savedSignIn";

// has mod.io email a sign-in code to email, saying where it went or why it
// couldn't; returns the exit code, 1 when it couldn't. emailCode is a test's stand-in
export async function emailSignInCodeCommand(
  email: string,
  say: (line: string) => void,
  emailCode: typeof emailSignInCode = emailSignInCode,
): Promise<number> {
  const emailed = await emailCode(email);
  if (isProblem(emailed)) {
    say(`couldn't email a sign-in code: ${emailed.problem}`);
    return 1;
  }
  say(`emailed a sign-in code to ${email}`);
  return 0;
}

// signs in to mod.io with the code the player was emailed, saving the sign-in in
// repo for downloads to send, and saying so or why it couldn't; returns the exit
// code, 1 when it couldn't. signIn is a test's stand-in
export async function signInWithCodeCommand(
  repo: string,
  code: string,
  say: (line: string) => void,
  signIn: typeof signInWithCode = signInWithCode,
): Promise<number> {
  const signedIn = await signIn(code);
  if (isProblem(signedIn)) {
    say(`couldn't sign in: ${signedIn.problem}`);
    return 1;
  }
  saveSignIn(repo, signedIn);
  say("signed in to mod.io");
  return 0;
}
