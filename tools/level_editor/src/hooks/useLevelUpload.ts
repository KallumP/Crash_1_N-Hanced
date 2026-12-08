import { useEffect, useState } from "react";
import type { LevelInfo } from "../api";
import { failureOutcome, uploadAfterSaving } from "../levelSharing";
import {
  fetchOwnLevel,
  uploadLevel,
  type OwnLevel,
  type Uploaded,
} from "../onlineApi";

// uploading the open level once the player's signed in: a new level, or a new
// version of the one it has
export function useLevelUpload(
  level: LevelInfo,
  signedIn: boolean | null,
  save: () => Promise<boolean>,
  // the player's sign-in was refused, so they have to sign in again
  onSignedOut: () => void,
) {
  // undefined until the level server says
  const [online, setOnline] = useState<OwnLevel | null | undefined>(undefined);
  const [problem, setProblem] = useState<string | null>(null);
  const [isBusy, setIsBusy] = useState(false);
  const [uploaded, setUploaded] = useState<Uploaded | null>(null);

  // why a request failed, or back to signing in if it was the sign-in that failed
  const showFailure = (error: unknown) => {
    const outcome = failureOutcome(error);
    if ("signOut" in outcome) {
      onSignedOut();
      return;
    }
    setProblem(outcome.problem);
  };

  useEffect(() => {
    setOnline(undefined);
    setUploaded(null);
    setProblem(null);
    if (!signedIn || level.included) {
      return;
    }
    fetchOwnLevel(level.name).then(setOnline, showFailure);
  }, [level, signedIn]);

  const sendUpload = async () => {
    const send = () => uploadLevel(level.name);
    const done = await uploadAfterSaving(save, send);
    if (!done) {
      setProblem("It didn't save, so it wasn't uploaded.");
      return;
    }
    setUploaded(done);
    setOnline(done.level);
  };

  const upload = async () => {
    if (isBusy) {
      return;
    }
    setProblem(null);
    setIsBusy(true);
    setUploaded(null);
    try {
      await sendUpload();
    } catch (error) {
      showFailure(error);
    } finally {
      setIsBusy(false);
    }
  };

  return { online, problem, isBusy, uploaded, upload };
}
