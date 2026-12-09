import { useEffect, useState } from "react";
import {
  fetchAccount,
  sendSignInEmail,
  signOut as signOutOnline,
  submitCreatorName,
  submitSignInCode,
} from "../onlineApi";
import { attempt, trySendCode, trySendCreatorName, trySendEmail } from "../signIn";
import { errorMessage } from "../errorMessage";

type SignInStep = "email" | "code";

// signing in to share levels: the player's email, then the code the level server
// emails them, then the first time, the creator name their levels go by
export function useOnlineAccount() {
  // null until the server says
  const [signedIn, setSignedIn] = useState<boolean | null>(null);
  const [creatorName, setCreatorName] = useState<string | null>(null);
  const [step, setStep] = useState<SignInStep>("email");
  const [email, setEmail] = useState("");
  const [code, setCode] = useState("");
  const [codeResent, setCodeResent] = useState(false);
  const [typedName, setTypedName] = useState("");
  const [problem, setProblem] = useState<string | null>(null);
  const [isBusy, setIsBusy] = useState(false);

  const loadAccount = async () => {
    const account = await fetchAccount();
    setCreatorName(account.creatorName);
    setSignedIn(account.signedIn);
  };

  useEffect(() => {
    loadAccount().catch((error) => setProblem(errorMessage(error)));
  }, []);

  // runs a step, busy until it's done, showing why if it failed; whether it worked
  const runStep = async (step: () => Promise<string | null>): Promise<boolean> => {
    setIsBusy(true);
    try {
      const failure = await step();
      setProblem(failure);
      return failure === null;
    } finally {
      setIsBusy(false);
    }
  };

  const sendEmail = async () => {
    if (await runStep(() => trySendEmail(email, sendSignInEmail))) {
      setStep("code");
    }
  };

  const sendNewCode = async () => {
    if (await runStep(() => trySendEmail(email, sendSignInEmail))) {
      setCode("");
      setCodeResent(true);
    }
  };

  const sendCode = async () => {
    const send = (cleanCode: string) => submitSignInCode(email.trim(), cleanCode);
    await runStep(async () => {
      const problem = await trySendCode(code, send);
      if (problem) {
        return problem;
      }
      return attempt(loadAccount);
    });
  };

  const sendCreatorName = async () => {
    if (await runStep(() => trySendCreatorName(typedName, submitCreatorName))) {
      setCreatorName(typedName.trim());
    }
  };

  const renamed = (newName: string) => setCreatorName(newName);

  // back to typing the email, to send another code
  const startAgain = () => {
    setStep("email");
    setCode("");
    setCodeResent(false);
    setProblem(null);
  };

  // back to the email step: the player signed out, or their sign-in ran out or was
  // refused
  const returnToSignIn = () => {
    setSignedIn(false);
    setCreatorName(null);
    startAgain();
  };

  const signOut = async () => {
    if (await runStep(() => attempt(signOutOnline))) {
      returnToSignIn();
    }
  };

  return {
    signedIn,
    creatorName,
    step,
    email,
    setEmail,
    code,
    setCode,
    codeResent,
    typedName,
    setTypedName,
    problem,
    isBusy,
    sendEmail,
    sendNewCode,
    sendCode,
    sendCreatorName,
    renamed,
    startAgain,
    signOut,
    returnToSignIn,
  };
}
