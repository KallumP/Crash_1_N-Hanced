import { errorMessage } from "./errorMessage";

const SAVE_FAILED = "couldn't save ";

export function saveErrorText(file: string, error: unknown): string {
  return `${SAVE_FAILED}${file}: ${errorMessage(error)}`;
}

// the error once a save has worked: a save's own error no longer holds
export function errorAfterSave(error: string | null): string | null {
  return error?.startsWith(SAVE_FAILED) ? null : error;
}
