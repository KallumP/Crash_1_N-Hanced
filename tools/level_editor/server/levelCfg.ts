// a level source's level.cfg (see doc/custom_levels.md): the turn, scale, sky,
// camera, music and title the level is built with (builder/levelCfg.ts reads it for the build),
// read and set by the editor, and the c1x version the editor last saved it on
import { existsSync, readFileSync, writeFileSync } from "node:fs";
import { join } from "node:path";
import {
  CAMERA_ANGLE_MAX,
  CAMERA_ANGLE_MIN,
  CAMERA_DISTANCE_MAX,
  CAMERA_DISTANCE_MIN,
  CAMERA_VIEWS,
  DEFAULT_CAMERA,
  isCameraAngle,
  isCameraDistance,
  isCameraView,
  type Camera,
  type CameraView,
} from "../src/camera";
import { DEFAULT_SCALE } from "../src/coords";
import {
  DEFAULT_MUSIC,
  DEFAULT_MUSIC_VOLUME,
  isAudioSongName,
  isMusicName,
  isMusicVolume,
  MUSIC_VOLUME_MAX,
  MUSIC_VOLUME_MIN,
} from "../src/music";
import { levelTitleProblem } from "../src/levelTitle";
import { DEFAULT_SKY, formatRgb, isSkySplit, parseRgb, SKY_ROWS, type Rgb, type Sky } from "../src/sky";
import { levelFolder } from "./levels";

export interface LevelCfg {
  turn: number;  // degrees the build turns the level about the up axis
  scale: number; // game units per blender metre
  sky: Sky;
  camera: Camera;
  music: string; // one of SOUNDTRACKS' names, or an audio file in the level's folder
  musicVolume: number; // how loud an audio file music plays, a percent of the game's music loudness
  title: string; // the title its loading screen shows, or "" for its folder's name (src/levelTitle.ts)
}

const TURNS = [0, 90, 180, 270]; // the build turns in steps of 90 degrees

const settingLine = (key: string) => new RegExp(`^\\s*${key}\\s*=`);

// the value of the last line setting key, or undefined if none does
function settingValue(text: string, key: string): string | undefined {
  const values = text.split(/\r?\n/).map((line) => new RegExp(`^\\s*${key}\\s*=(.*)$`).exec(line)?.[1].trim());
  return values.filter((value) => value !== undefined).pop();
}

function parseWholeNumber(text: string, key: string, fallback: number): number {
  const value = settingValue(text, key);
  return value !== undefined && /^-?\d+$/.test(value) ? Number(value) : fallback;
}

function parseColour(text: string, key: string, fallback: Rgb): Rgb {
  const value = settingValue(text, key);
  return (value !== undefined && parseRgb(value)) || fallback;
}

function parseSky(text: string): Sky {
  const split = parseWholeNumber(text, "sky_split", DEFAULT_SKY.split);
  return {
    top: parseColour(text, "sky_top", DEFAULT_SKY.top),
    bottom: parseColour(text, "sky_bottom", DEFAULT_SKY.bottom),
    split: isSkySplit(split) ? split : DEFAULT_SKY.split,
  };
}

// the camera's view: behind crash if it isn't set (or isn't behind or side)
function parseCameraView(text: string): CameraView {
  const view = settingValue(text, "camera_view");
  if (isCameraView(view)) {
    return view;
  }
  return DEFAULT_CAMERA.view;
}

function parseCamera(text: string): Camera {
  const distance = Number(settingValue(text, "camera_distance"));
  const angle = Number(settingValue(text, "camera_angle"));
  return {
    distance: isCameraDistance(distance) ? distance : DEFAULT_CAMERA.distance,
    angle: isCameraAngle(angle) ? angle : DEFAULT_CAMERA.angle,
    view: parseCameraView(text),
  };
}

const isSongName = (music: string) => isMusicName(music) || isAudioSongName(music);

// the music: a soundtrack's name or an audio file's, jungle rollers' if it's neither
function parseMusic(text: string): string {
  const music = settingValue(text, "music");
  if (music !== undefined && isSongName(music)) {
    return music;
  }
  return DEFAULT_MUSIC;
}

// how loud the level's own song plays, 100 if it isn't set (or is set wrong)
function parseMusicVolume(text: string): number {
  const volume = parseWholeNumber(text, "music_volume", DEFAULT_MUSIC_VOLUME);
  if (!isMusicVolume(volume)) {
    return DEFAULT_MUSIC_VOLUME;
  }
  return volume;
}

// the title, or "" (the folder's name) if it isn't set or can't be drawn
function parseTitle(text: string): string {
  const title = settingValue(text, "title");
  if (title === undefined || levelTitleProblem(title)) {
    return "";
  }
  return title;
}

// turn, scale, sky, camera, music and title from level.cfg's text, the defaults for what it doesn't set (or sets wrong)
export function parseLevelCfg(text: string): LevelCfg {
  return {
    turn: parseWholeNumber(text, "turn", 0),
    scale: parseWholeNumber(text, "scale", DEFAULT_SCALE),
    sky: parseSky(text),
    camera: parseCamera(text),
    music: parseMusic(text),
    musicVolume: parseMusicVolume(text),
    title: parseTitle(text),
  };
}

const isColour = (colour: Rgb) => colour.length === 3 && colour.every((part) => Number.isInteger(part) && part >= 0 && part <= 255);

function checkLevelCfg(cfg: LevelCfg): void {
  if (!TURNS.includes(cfg.turn)) {
    throw new Error(`turn has to be 0, 90, 180 or 270, not ${cfg.turn}`);
  }
  if (!Number.isInteger(cfg.scale) || cfg.scale <= 0) {
    throw new Error(`scale has to be a whole number above 0, not ${cfg.scale}`);
  }
  for (const [key, colour] of [["sky_top", cfg.sky.top], ["sky_bottom", cfg.sky.bottom]] as const) {
    if (!isColour(colour)) {
      throw new Error(`${key} has to be red, green, blue (0 to 255 each), not ${colour.join(", ")}`);
    }
  }
  if (!isSkySplit(cfg.sky.split)) {
    throw new Error(`sky_split has to be 0 to ${SKY_ROWS}, not ${cfg.sky.split}`);
  }
  if (!isCameraDistance(cfg.camera.distance)) {
    throw new Error(`camera_distance has to be ${CAMERA_DISTANCE_MIN} to ${CAMERA_DISTANCE_MAX}, not ${cfg.camera.distance}`);
  }
  if (!isCameraAngle(cfg.camera.angle)) {
    throw new Error(`camera_angle has to be ${CAMERA_ANGLE_MIN} to ${CAMERA_ANGLE_MAX}, not ${cfg.camera.angle}`);
  }
  if (!isCameraView(cfg.camera.view)) {
    throw new Error(`camera_view has to be ${CAMERA_VIEWS.join(" or ")}, not ${cfg.camera.view}`);
  }
  if (!isSongName(cfg.music)) {
    throw new Error(`music has to be one of the game's songs, or an audio file, not ${cfg.music}`);
  }
  if (!isMusicVolume(cfg.musicVolume)) {
    throw new Error(`music_volume has to be ${MUSIC_VOLUME_MIN} to ${MUSIC_VOLUME_MAX}, not ${cfg.musicVolume}`);
  }
  const titleProblem = levelTitleProblem(cfg.title);
  if (titleProblem) {
    throw new Error(titleProblem);
  }
}

// the title's line: "title =" alone for none, the folder's name
function titleLine(title: string): string {
  if (title === "") {
    return "title =";
  }
  return `title = ${title}`;
}

// each setting's line, and whether it's its default (a default sky, camera or music setting is only written over a line it already has)
function settingLines(cfg: LevelCfg): [string, string, boolean][] {
  return [
    ["turn", `turn = ${cfg.turn}`, false],
    ["scale", `scale = ${cfg.scale}`, false],
    ["sky_split", `sky_split = ${cfg.sky.split}`, cfg.sky.split === DEFAULT_SKY.split],
    ["sky_top", `sky_top = ${formatRgb(cfg.sky.top)}`, formatRgb(cfg.sky.top) === formatRgb(DEFAULT_SKY.top)],
    ["sky_bottom", `sky_bottom = ${formatRgb(cfg.sky.bottom)}`, formatRgb(cfg.sky.bottom) === formatRgb(DEFAULT_SKY.bottom)],
    ["camera_distance", `camera_distance = ${cfg.camera.distance}`, cfg.camera.distance === DEFAULT_CAMERA.distance],
    ["camera_angle", `camera_angle = ${cfg.camera.angle}`, cfg.camera.angle === DEFAULT_CAMERA.angle],
    ["camera_view", `camera_view = ${cfg.camera.view}`, cfg.camera.view === DEFAULT_CAMERA.view],
    ["music", `music = ${cfg.music}`, cfg.music === DEFAULT_MUSIC],
    ["music_volume", `music_volume = ${cfg.musicVolume}`, cfg.musicVolume === DEFAULT_MUSIC_VOLUME],
    ["title", titleLine(cfg.title), cfg.title === ""],
  ];
}

// level.cfg's text with each setting's line changed, or added at the end unless
// it's its default, keeping its comments, other lines and line endings
function setSettingLines(text: string, settings: [string, string, boolean][]): string {
  const eol = text.includes("\r\n") ? "\r\n" : "\n";
  const lines = text === "" ? [] : text.split(/\r?\n/);
  if (lines[lines.length - 1] === "") {
    lines.pop(); // the newline at the end, which goes back after the last line
  }
  for (const [key, line, isDefault] of settings) {
    const existing = lines.findIndex((candidate) => settingLine(key).test(candidate));
    if (existing >= 0) {
      lines[existing] = line;
    } else if (!isDefault) {
      lines.push(line);
    }
  }
  return [...lines, ""].join(eol);
}

// level.cfg's text with turn, scale, the sky, camera, music and title set (the sky's,
// camera's, music's and title's lines only if they aren't the defaults or it has them)
export function setLevelCfg(text: string, cfg: LevelCfg): string {
  checkLevelCfg(cfg);
  return setSettingLines(text, settingLines(cfg));
}

// level.cfg's text saying the c1x version it was last saved on, which the launcher shows
export function setMadeOnVersion(text: string, version: string): string {
  return setSettingLines(text, [["c1x_version", `c1x_version = ${version}`, false]]);
}

const cfgPath = (root: string, name: string) => join(levelFolder(root, name), "level.cfg");

// level.cfg's text, "" if there isn't one
function readCfgText(path: string): string {
  if (!existsSync(path)) {
    return "";
  }
  return readFileSync(path, "utf8");
}

// level_src/<name>'s level.cfg changed by change, making it if there isn't one
function changeLevelCfgFile(root: string, name: string, change: (text: string) => string): void {
  const path = cfgPath(root, name);
  writeFileSync(path, change(readCfgText(path)));
}

// turn, scale and sky for level_src/<name>, the defaults without a level.cfg
export function readLevelCfg(root: string, name: string): LevelCfg {
  return parseLevelCfg(readCfgText(cfgPath(root, name)));
}

// sets turn, scale and sky in level_src/<name>'s level.cfg, making it if there isn't one
export function writeLevelCfg(root: string, name: string, cfg: LevelCfg): void {
  changeLevelCfgFile(root, name, (text) => setLevelCfg(text, cfg));
}

export function writeMadeOnVersion(root: string, name: string, version: string): void {
  changeLevelCfgFile(root, name, (text) => setMadeOnVersion(text, version));
}
