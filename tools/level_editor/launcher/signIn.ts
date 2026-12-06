// c1x_tools sign-in-email <email>: signing in to mod.io from the launcher's
// Online levels, for a player to download levels while the game isn't live
import { isProblem } from "../scripts/answer";
import { emailSignInCode } from "../scripts/modio";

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
