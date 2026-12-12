// the files a shared level holds, both when it's zipped and when it's unzipped:
// the map, its materials' images (as builder/images.ts reads), level.cfg, the
// json files and its songs. anything else, like a script, is left out, so a
// shared level can't carry it
import { isAudioSongName } from "../src/music";

const LEVEL_FILE = /\.(obj|mtl|png|jpe?g|tiff?|cfg|json)$/i;

export const isLevelsKindOfFile = (file: string): boolean =>
  !file.startsWith(".") && (LEVEL_FILE.test(file) || isAudioSongName(file));
