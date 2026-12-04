import type { ActionStatus } from "./hooks/useLevelActions";

export function bootedStatus(name: string): ActionStatus {
  return { text: "" };
}

export function statusAfterEdit(status: ActionStatus | null): ActionStatus | null {
  return status;
}
