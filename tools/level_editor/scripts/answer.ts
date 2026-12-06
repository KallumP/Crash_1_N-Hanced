// what a call answered, or why there's no answer, for the calls the tools make
// online (mod.io, GitHub) and what they do with it

export type Answer<T> = T | Problem;
// signedOut when mod.io refused the player's token; status, the http status of
// a request that was refused
export type Problem = { problem: string; signedOut?: true; status?: number };

export const isProblem = <T>(answer: Answer<T>): answer is Problem =>
  typeof answer === "object" && answer !== null && "problem" in answer;
