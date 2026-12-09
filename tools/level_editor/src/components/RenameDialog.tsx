// changing the player's creator name, in a popup over the Share dialog
import { useState } from "react";
import { submitDisplayName } from "../onlineApi";
import { NAME_LENGTH, trySendRename } from "../signIn";
import "./ShareDialog.css";

export default function RenameDialog({ currentName, onRenamed, onClose }: {
  currentName: string;
  onRenamed: (name: string) => void;
  onClose: () => void;
}) {
  const [typed, setTyped] = useState(currentName);
  const [problem, setProblem] = useState<string | null>(null);
  const [isBusy, setIsBusy] = useState(false);

  const save = async () => {
    setIsBusy(true);
    const failure = await trySendRename(typed, currentName, submitDisplayName);
    setIsBusy(false);
    if (failure) {
      setProblem(failure);
      return;
    }
    onRenamed(typed.trim());
  };

  return (
    <div
      className="share-backdrop rename-backdrop"
      onClick={(event) => { event.stopPropagation(); onClose(); }}
    >
      <section
        className="share-dialog"
        role="dialog"
        aria-label="Change creator name"
        onClick={(event) => event.stopPropagation()}
      >
        <h2>Change creator name</h2>
        <form onSubmit={(event) => { event.preventDefault(); save(); }}>
          <p>Players see it as the author of every level you share.</p>
          <input
            placeholder="Your creator name"
            maxLength={NAME_LENGTH.max}
            value={typed}
            onChange={(event) => setTyped(event.target.value)}
            autoFocus
          />
          {problem && <p className="error">{problem}</p>}
          <footer className="share-footer">
            <button type="button" onClick={onClose}>Cancel</button>
            <button type="submit" className="share-primary" disabled={isBusy}>Save</button>
          </footer>
        </form>
      </section>
    </div>
  );
}
