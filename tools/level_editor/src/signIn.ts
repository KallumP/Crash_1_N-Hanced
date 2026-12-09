// checking and sending what the player types to sign in: their email, then the
// code the level server emails them, then the first time, a creator name
import { errorMessage } from "./errorMessage";

const EMAIL = /^[^@\s]+@[^@\s]+$/;
const CODE = /^\d{6}$/;
export const NAME_LENGTH = { min: 2, max: 32 }; // as the profiles table checks
export const NAME_LENGTH_PROBLEM = `A name is ${NAME_LENGTH.min} to ${NAME_LENGTH.max} characters long.`;

export function emailProblem(email: string): string | null {
  if (!EMAIL.test(email.trim())) {
    return "Type your email.";
  }
  return null;
}

// the code as the level server takes it, from what was typed
export const typedSignInCode = (typed: string) => typed.replace(/\s/g, "");

export function signInCodeProblem(code: string): string | null {
  if (!CODE.test(code)) {
    return "The emailed code is 6 digits.";
  }
  return null;
}

export function codeSentText(email: string, codeResent: boolean): string {
  if (codeResent) {
    return `We emailed a new code to ${email}.`;
  }
  return `We emailed a code to ${email}.`;
}

export function creatorNameProblem(name: string): string | null {
  const { length } = name.trim();
  if (length < NAME_LENGTH.min || length > NAME_LENGTH.max) {
    return NAME_LENGTH_PROBLEM;
  }
  return null;
}

// sends to the editor server, or a test's stand-in for it
type Send = (text: string) => Promise<void>;

// runs a request; why it failed, or null if it didn't
export async function attempt(request: () => Promise<void>): Promise<string | null> {
  try {
    await request();
    return null;
  } catch (error) {
    return errorMessage(error);
  }
}

// sends the email typed, without the spaces around it; why it wasn't sent (it isn't
// an email, or the server refused it), or null if it was
export async function trySendEmail(typed: string, send: Send): Promise<string | null> {
  const email = typed.trim();
  return emailProblem(email) ?? attempt(() => send(email));
}

// sends the code typed, as the level server takes it; why it wasn't sent (it
// isn't a code, or the server refused it), or null if it was
export async function trySendCode(typed: string, send: Send): Promise<string | null> {
  const code = typedSignInCode(typed);
  return signInCodeProblem(code) ?? attempt(() => send(code));
}

// sends the name typed, without the spaces around it; why it wasn't sent (it's
// too short or long, or the server refused it), or null if it was
export async function trySendCreatorName(typed: string, send: Send): Promise<string | null> {
  const name = typed.trim();
  return creatorNameProblem(name) ?? attempt(() => send(name));
}

// sends a new name for the player called current, as trySendCreatorName does;
// it isn't sent when it's the name they have
export async function trySendRename(typed: string, current: string, send: Send): Promise<string | null> {
  if (typed.trim() === current) {
    return "That's your name already.";
  }
  return trySendCreatorName(typed, send);
}
