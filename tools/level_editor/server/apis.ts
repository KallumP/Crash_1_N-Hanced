// the editor's apis, by the path each is under, for vite's dev server
// (plugin.ts) and the editor server in the tools exe (editorServer.ts)
import { levelsApiSavingAs, type Api } from "./api";
import { onlineApi } from "./onlineApi";

// version is the c1x version the editor marks the levels it saves with
export function editorApis(version: string): [string, Api][] {
  return [
    ["/api/levels", levelsApiSavingAs(version)],
    ["/api/online", onlineApi],
  ];
}
