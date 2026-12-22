// the c1x version the running editor saves levels as made on: the release the
// launcher that started it was built as (c1x_tools editor <version>), else a dev build's
import { DEV_BUILD_VERSION } from "../scripts/releaseVersion";

let editorVersion = DEV_BUILD_VERSION;

export function setEditorVersion(version: string): void {
  editorVersion = version;
}

export const savingVersion = () => editorVersion;
