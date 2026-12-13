import { isAudioSongName } from "../src/music";

// the map, its materials' images (as builder/images.ts reads), level.cfg, the json
// files and songs. anything else, like a script, is left out so a shared level can't carry it
const LEVEL_FILE = /\.(obj|mtl|png|jpe?g|tiff?|cfg|json)$/i;

export const isShareableFile = (file: string): boolean =>
  !file.startsWith(".") && (LEVEL_FILE.test(file) || isAudioSongName(file));
