export function saveErrorText(file: string, error: unknown): string {
  return `${file}${String(error)}`;
}

export function errorAfterSave(error: string | null): string | null {
  return error;
}
