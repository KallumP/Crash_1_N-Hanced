import { useEffect, useState } from "react";
import {
  fetchAccount,
  sendSignInEmail,
  signOut as signOutOnline,
  submitDisplayName,
  submitSignInCode,
} from "../onlineApi";
import { attempt, trySendCode, trySendDisplayName, trySendEmail } from "../signIn";
import { errorMessage } from "../errorMessage";

type SignInStep = "email" | "code";

// signing in to share levels: the player's email, then the code the level server
// emails them, then the first time, the display name their levels go by
export function useOnlineAccount() {
  // null until the server says
  const [signedIn, setSignedIn] = useState<boolean | null>(null);
  const [displayName, setDisplayName] = useState<string | null>(null);
  const [step, setStep] = useState<SignInStep>("email");
  const [email, setEmail] = useState("");
  const [code, setCode] = useState("");
  const [isNewCode, setIsNewCode] = useState(false);
  const [name, setName] = useState("");
  const [problem, setProblem] = useState<string | null>(null);
  const [isBusy, setIsBusy] = useState(false);

  const loadAccount = async () => {
    const account = await fetchAccount();
    setDisplayName(account.displayName);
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
      setIsNewCode(true);
    }
  };

  const sendCode = async () => {
    const send = (typed: string) => submitSignInCode(email.trim(), typed);
    await runStep(async () => await trySendCode(code, send) ?? attempt(loadAccount));
  };

  const sendDisplayName = async () => {
    if (await runStep(() => trySendDisplayName(name, submitDisplayName))) {
      setDisplayName(name.trim());
    }
  };

  const renamed = (newName: string) => setDisplayName(newName);

  // back to typing the email, to send another code
  const startAgain = () => {
    setStep("email");
    setCode("");
    setIsNewCode(false);
    setProblem(null);
  };

  // back to the email step: the player signed out, or their sign-in ran out or was
  // refused
  const returnToSignIn = () => {
    setSignedIn(false);
    setDisplayName(null);
    startAgain();
  };

  const signOut = async () => {
    if (await runStep(() => attempt(signOutOnline))) {
      returnToSignIn();
    }
  };

  return {
    signedIn,
    displayName,
    step,
    email,
    setEmail,
    code,
    setCode,
    isNewCode,
    name,
    setName,
    problem,
    isBusy,
    sendEmail,
    sendNewCode,
    sendCode,
    sendDisplayName,
    renamed,
    startAgain,
    signOut,
    returnToSignIn,
  };
}
