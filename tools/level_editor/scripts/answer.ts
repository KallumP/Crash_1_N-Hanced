// what a call answered, or why there's no answer, for the calls the tools make
// online (the level server, GitHub) and what they do with it

export type Answer<T> = T | Problem;
// signedOut when the level server refused the player's sign-in; status, the http status of
// a request that was refused, and code, the level server's error code for it
export type Problem = { problem: string; signedOut?: true; status?: number; code?: string };

export const isProblem = <T>(answer: Answer<T>): answer is Problem =>
  typeof answer === "object" && answer !== null && "problem" in answer;
