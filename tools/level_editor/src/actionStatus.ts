import { builtText } from "./buildOutput";
import type { ActionStatus } from "./hooks/useLevelActions";

// what the editor says after building a level
export function builtStatus(name: string, warnings: string[], output: string): ActionStatus {
  return { text: builtText(name, warnings), detail: output, outdatedByChanges: true };
}

// what the editor says after setting a level as the game's custom level
export function bootedStatus(name: string): ActionStatus {
  return { text: `CUSTOM LEVEL on the game's title screen starts ${name}`, outdatedByChanges: true };
}

// the status, unless the level's unsaved changes make it out of date
export function statusThatHolds(status: ActionStatus | null, unsaved: boolean): ActionStatus | null {
  return unsaved && status?.outdatedByChanges ? null : status;
}
