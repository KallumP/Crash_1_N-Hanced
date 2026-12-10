// building a level from its source, a map modelled in blender (see
// doc/custom_levels.md): its faces as the level's geometry and collision,
// crash, and the objects its objects.json places, from the base level. the
// level goes to build/levels/<name>, next to the game
import { existsSync, readdirSync, readFileSync, statSync } from "node:fs";
import { basename, dirname, extname, join, normalize, relative } from "node:path";
import { fileNameOf, isOutsideFolder } from "../src/imagePaths";
import type { LevelObject } from "../src/objects";
import { copyAudioSong, writeAudioSongVolume } from "./audioSong";
import { BASE_LEVEL } from "./baseLevel";
import { TooBig } from "./fit";
import { writeGameTextures } from "./gameTextures";
import { readImage, type RgbImage } from "./images";
import { levelOptions, type LevelOptions } from "./levelCfg";
import { setLoadingImage } from "./loadingImage";
import { loadingImageFor } from "./loadingSign";
import { readLevel } from "./levelFiles";
import { checkOutlinesHaveSwitches, duplicateWarnings, readObjectsFile } from "./levelObjects";
import { writeLevel } from "./levelWriting";
import { makeMap } from "./makeMap";
import { readMtl } from "./obj";
import { errorMessage } from "../src/errorMessage";

export interface BuildOptions {
  streamsDir: string;
  levelsDir: string;
  log: (line: string) => void; // what the build says: warnings, then what it wrote or why it failed
}

const isFolder = (path: string) => existsSync(path) && statSync(path).isDirectory();

// the level source to build: a level's name (its folder in sourcesDir), or a path to one
export function levelSourcePath(nameOrPath: string, sourcesDir: string): string {
  const named = join(sourcesDir, nameOrPath);
  return !existsSync(nameOrPath) && isFolder(named) ? named : nameOrPath;
}

// the .obj to build a level from, and the level's name, for path: a level
// source's folder (holding its one .obj, named after the folder) or a .obj (named after the file)
export function levelSource(path: string): { objPath: string; name: string } {
  const source = normalize(path).replace(/[\\/]+$/, "");
  if (!isFolder(source)) {
    return { objPath: source, name: basename(source, extname(source)) };
  }
  const objs = readdirSync(source).filter((file) => file.toLowerCase().endsWith(".obj")).sort();
  if (objs.length !== 1) {
    throw new Error(`${source} has ${objs.length} .obj files; a level source's folder needs exactly one`);
  }
  return { objPath: join(source, objs[0]), name: basename(source) };
}

// the .mtl files a .obj's text names
const materialLibraries = (text: string) => text.split(/\r?\n/).map((line) => line.trim().split(/\s+/))
  .filter(([keyword]) => keyword === "mtllib").map(([, ...name]) => name.join(" "));

function readImageOrWarn(path: string, material: string, warn: (line: string) => void): RgbImage | null {
  if (!existsSync(path)) {
    warn(`warning: ${path} (material ${material}) not found, so it is untextured`);
    return null;
  }
  try {
    return readImage(path);
  } catch (error) {
    warn(`warning: ${errorMessage(error)} (material ${material}), so it is untextured`);
    return null;
  }
}

// where a material's image is (see src/imagePaths.ts): the path its .mtl gives,
// when that's a file in the level's folder; else the folder's file of the same
// name, so copying the images in is all it takes; else the path, with a warning
// when it's a file outside the folder, as a level that's shared won't have it
function levelImagePath(folder: string, imagePath: string, material: string, warn: (line: string) => void): string {
  const outside = isOutsideFolder(relative(folder, imagePath));
  if (!outside && existsSync(imagePath)) {
    return imagePath;
  }
  const inFolder = join(folder, fileNameOf(imagePath));
  if (existsSync(inFolder)) {
    return inFolder;
  }
  if (outside && existsSync(imagePath)) {
    warn(`warning: ${imagePath} (material ${material}) isn't in the level's folder, so anyone you share the level with won't have it: copy it in`);
  }
  return imagePath;
}

// each material's image, from the .mtl files a .obj (its path and text) names,
// next to it. missing files are skipped with a warning
export function mapImages(objPath: string, text: string, warn: (line: string) => void): Map<string, RgbImage> {
  const images = new Map<string, RgbImage>();
  for (const library of materialLibraries(text)) {
    const mtlPath = join(dirname(objPath), library);
    if (!existsSync(mtlPath)) {
      warn(`warning: ${mtlPath} not found, so its materials are untextured`);
      continue;
    }
    for (const [material, imagePath] of readMtl(readFileSync(mtlPath, "utf8"), dirname(mtlPath))) {
      const image = readImageOrWarn(levelImagePath(dirname(objPath), imagePath, material, warn), material, warn);
      if (image) {
        images.set(material, image);
      }
    }
  }
  return images;
}

// the largest scale (rounded down to a 10) at which a map that was too big at scale fits
export function fittingScale(scale: number, tooBig: TooBig): number {
  const fits = Math.trunc((scale * (tooBig.sideMax - tooBig.fixed)) / (tooBig.extent - tooBig.fixed));
  return Math.floor(fits / 10) * 10;
}

interface LevelSource {
  objPath: string;
  name: string;
  options: LevelOptions;
  objects: LevelObject[];
}

function readLevelSource(source: string): LevelSource {
  const { objPath, name } = levelSource(source);
  const folder = dirname(objPath);
  const objects = readObjectsFile(folder);
  checkOutlinesHaveSwitches(objects);
  return { objPath, name, options: levelOptions(folder), objects };
}

function failureMessage(error: unknown, source: string, scale: number): string {
  if (error instanceof TooBig) {
    return `${source}: at scale ${scale} it's ${error.extent} units along ${"xyz"[error.axis]}, and the game's collision only `
      + `reaches ${error.sideMax}. set its scale to ${fittingScale(scale, error)} or less (under Level in the level editor)`;
  }
  return `${source}: ${errorMessage(error)}`;
}

function writeBuiltLevel(level: LevelSource, build: BuildOptions): void {
  const { streamsDir, levelsDir, log } = build;
  const { objPath, name, options, objects } = level;
  const folder = dirname(objPath);
  const text = readFileSync(objPath, "utf8");
  writeGameTextures(folder, streamsDir);
  const images = mapImages(objPath, text, log);
  const readOtherLevel = (lid: number) => readLevel(streamsDir, lid);
  const base = readLevel(streamsDir, BASE_LEVEL.lid);
  const settings = { ...options, images, objects, readOtherLevel, warn: log };
  const built = makeMap(base, text, settings);
  setLoadingImage(built, loadingImageFor(folder, options.title, streamsDir));
  writeLevel(built, levelsDir, name);
  copyAudioSong(folder, levelsDir, name, options.music);
  writeAudioSongVolume(levelsDir, name, options.music, options.musicVolume);
}

function logGameFilesMissing({ streamsDir, log }: BuildOptions): void {
  log("the game's files haven't been added yet, and custom levels are built from them: "
    + `put them in ${streamsDir} (the top of the launcher, or doc/running.md, says how)`);
}

// builds the level source at source (a folder or a .obj) into levelsDir; whether it did.
// the game's files are looked for first, as the launcher takes a build that failed
// without them to have failed for that
export function buildLevel(source: string, build: BuildOptions): boolean {
  if (!existsSync(join(build.streamsDir, `${BASE_LEVEL.file}.nsd`))) {
    logGameFilesMissing(build);
    return false;
  }
  let level: LevelSource;
  try {
    level = readLevelSource(source);
  } catch (error) {
    build.log(errorMessage(error));
    return false;
  }
  duplicateWarnings(level.objects).forEach((warning) => build.log(warning));
  try {
    writeBuiltLevel(level, build);
  } catch (error) {
    build.log(failureMessage(error, source, level.options.scale));
    return false;
  }
  build.log(`wrote ${join(build.levelsDir, level.name)}`);
  return true;
}
