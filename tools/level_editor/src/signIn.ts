export const emailProblem = (_email: string): string | null => null;
export const signInCodeProblem = (_code: string): string | null => null;
export const displayNameProblem = (_name: string): string | null => null;
export const typedSignInCode = (typed: string) => typed;
type Send = (text: string) => Promise<void>;
export const trySendEmail = async (_typed: string, _send: Send): Promise<string | null> => "todo";
export const trySendCode = async (_typed: string, _send: Send): Promise<string | null> => "todo";
export const trySendDisplayName = async (_typed: string, _send: Send): Promise<string | null> => "todo";
