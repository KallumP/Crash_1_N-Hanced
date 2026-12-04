import type { ActionStatus } from "./hooks/useLevelActions";

// what the editor says after setting a level as the game's custom level
export function bootedStatus(name: string): ActionStatus {
  return { text: `CUSTOM LEVEL on the game's title screen starts ${name}`, booted: true };
}

// the status once the level has changes: the boot text no longer says what the game would start
export function statusAfterEdit(status: ActionStatus | null): ActionStatus | null {
  return status?.booted ? null : status;
}

export function statusThatHolds(status: ActionStatus | null, unsaved: boolean): ActionStatus | null {
  return status;
}
