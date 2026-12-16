// sharing the open level online: signing in, picking a creator name the first
// time, whether it's online already, and uploading it
import { useState } from "react";
import type { LevelInfo } from "../api";
import { useLevelUpload } from "../hooks/useLevelUpload";
import { useOnlineAccount } from "../hooks/useOnlineAccount";
import {
  onlineText,
  showsUpAsText,
  uploadButtonText,
  uploadedText,
} from "../levelSharing";
import { codeSentText, NAME_LENGTH } from "../signIn";
import RenameDialog from "./RenameDialog";
import "./ShareDialog.css";

const INCLUDED_LEVEL_TEXT = "This level comes with Crash 1 N-Hanced, so it can't be shared.";

export default function ShareDialog({ level, title, save, onClose }: {
  level: LevelInfo;
  title: string; // level.cfg's title as it's edited, or "" for its folder's name
  // saves the level first, as the upload zips its files; whether it saved
  save: () => Promise<boolean>;
  onClose: () => void;
}) {
  const account = useOnlineAccount();
  const canUpload = account.signedIn === true && account.creatorName !== null;
  const levelUpload = useLevelUpload(level, canUpload, save, account.returnToSignIn);
  const [isRenaming, setIsRenaming] = useState(false);

  const renderEmailStep = () => (
    <form onSubmit={(event) => { event.preventDefault(); account.sendEmail(); }}>
      <p>Sign in to share levels. We'll email you a code to sign in with.</p>
      <input
        type="email"
        placeholder="Email"
        value={account.email}
        onChange={(event) => account.setEmail(event.target.value)}
        autoFocus
      />
      <button type="submit" disabled={account.isBusy}>Email me a code</button>
    </form>
  );

  const renderCodeStep = () => (
    <form onSubmit={(event) => { event.preventDefault(); account.sendCode(); }}>
      <p>{codeSentText(account.email.trim(), account.codeResent)}</p>
      <input
        placeholder="Code"
        value={account.code}
        onChange={(event) => account.setCode(event.target.value)}
        autoFocus
      />
      <button type="submit" disabled={account.isBusy}>Sign in</button>
      <button type="button" disabled={account.isBusy} onClick={account.sendNewCode}>
        Send a new code
      </button>
      <button type="button" disabled={account.isBusy} onClick={account.startAgain}>
        Use another email
      </button>
    </form>
  );

  const renderNameStep = () => (
    <form onSubmit={(event) => { event.preventDefault(); account.sendCreatorName(); }}>
      <p>
        Pick your creator name. It's your name, not the level's: players see it as
        the author of every level you share. You can change it later from Share.
      </p>
      <input
        placeholder="Your creator name"
        maxLength={NAME_LENGTH.max}
        value={account.typedName}
        onChange={(event) => account.setTypedName(event.target.value)}
        autoFocus
      />
      <button type="submit" disabled={account.isBusy}>Save creator name</button>
    </form>
  );

  const renderSignIn = () => {
    if (account.step === "code") {
      return renderCodeStep();
    }
    return renderEmailStep();
  };

  // whether the level's online already
  const renderOnlineLine = () => {
    const { online } = levelUpload;
    if (online === undefined) {
      return <p>Checking whether it's online...</p>;
    }
    return <p>{onlineText(online !== null)}</p>;
  };

  // why the last request failed, or that the upload worked
  const renderUploadResult = () => {
    const { uploaded, problem } = levelUpload;
    if (problem) {
      return <p className="error">{problem}</p>;
    }
    if (!uploaded) {
      return null;
    }
    return <p className="share-success">{uploadedText(uploaded)}</p>;
  };

  const renderUploadButton = () => {
    const { online, isBusy, upload } = levelUpload;
    if (isBusy) {
      return <button className="share-primary" disabled>Uploading...</button>;
    }
    return (
      <button className="share-primary" disabled={online === undefined} onClick={upload}>
        {uploadButtonText(Boolean(online))}
      </button>
    );
  };

  // that the player's signed in, under the title, with a way out
  const renderAccountLine = () => (
    <div className="share-account">
      <span>Signed in as {account.creatorName}</span>
      <button disabled={account.isBusy} onClick={() => setIsRenaming(true)}>Change name</button>
      <button disabled={account.isBusy} onClick={account.signOut}>Sign out</button>
    </div>
  );

  const renderSignedIn = () => (
    <>
      {renderAccountLine()}
      <p>{showsUpAsText(title, level.name)}</p>
      {renderOnlineLine()}
      {renderUploadResult()}
    </>
  );

  const renderShareContent = () => {
    if (level.included) {
      return <p>{INCLUDED_LEVEL_TEXT}</p>;
    }
    if (account.signedIn === null) {
      return <p>Checking whether you're signed in...</p>;
    }
    if (!account.signedIn) {
      return renderSignIn();
    }
    if (account.creatorName === null) {
      return renderNameStep();
    }
    return renderSignedIn();
  };

  const renderShareFooter = () => (
    <footer className="share-footer">
      <button onClick={onClose}>Close</button>
      {canUpload && !level.included && renderUploadButton()}
    </footer>
  );

  return (
    <div className="share-backdrop" onClick={onClose}>
      <section
        className="share-dialog"
        role="dialog"
        aria-label="Share level"
        onClick={(event) => event.stopPropagation()}
      >
        <h2>Share {level.name}</h2>
        {renderShareContent()}
        {account.problem && <p className="error">{account.problem}</p>}
        {renderShareFooter()}
      </section>
      {isRenaming && account.creatorName !== null && (
        <RenameDialog
          currentName={account.creatorName}
          onRenamed={(name) => { account.renamed(name); setIsRenaming(false); }}
          onClose={() => setIsRenaming(false)}
        />
      )}
    </div>
  );
}
