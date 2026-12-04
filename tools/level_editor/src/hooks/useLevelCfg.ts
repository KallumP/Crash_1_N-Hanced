import { useEffect, useState } from "react";
import { fetchLevelCfg, saveLevelCfg, type LevelCfg, type LevelInfo } from "../api";
import { DEFAULT_CAMERA, type Camera } from "../camera";
import { DEFAULT_SCALE } from "../coords";
import { DEFAULT_MUSIC, DEFAULT_MUSIC_VOLUME } from "../music";
import { DEFAULT_SKY, isSameSky } from "../sky";
import { errorMessage } from "../errorMessage";
import { saveErrorText } from "../saveError";

const isSameCamera = (first: Camera, second: Camera) => first.distance === second.distance && first.angle === second.angle && first.view === second.view;

const sameCfg = (first: LevelCfg, second: LevelCfg) =>
  first.turn === second.turn && first.scale === second.scale && isSameSky(first.sky, second.sky) && isSameCamera(first.camera, second.camera)
  && first.music === second.music && first.musicVolume === second.musicVolume && first.title === second.title;

// the level list's scale, until level.cfg is read, so boxes don't change size as it opens
const listedCfg = (level: LevelInfo | null): LevelCfg => ({ turn: 0, scale: level ? level.scale : DEFAULT_SCALE, sky: DEFAULT_SKY, camera: DEFAULT_CAMERA, music: DEFAULT_MUSIC, musicVolume: DEFAULT_MUSIC_VOLUME, title: "" });

// the open level's turn, scale, sky, camera, music and title as they're edited: read from its level.cfg when it
// opens, and written back on save. unsaved is whether they differ from the file, and isLoaded whether
// the open level's has been read (or failed to be)
export function useLevelCfg(level: LevelInfo | null, onError: (message: string) => void) {
  const [cfg, setCfg] = useState<LevelCfg>(listedCfg(level));
  const [savedCfg, setSavedCfg] = useState<LevelCfg>(listedCfg(level));
  const [loadedLevel, setLoadedLevel] = useState<LevelInfo | null>(null); // the level whose level.cfg has been read

  useEffect(() => {
    setCfg(listedCfg(level));
    setSavedCfg(listedCfg(level));
    if (!level) {
      return;
    }
    let isLatestLoad = true; // false once the level changes, so a late load is dropped
    const loadCfg = async () => {
      try {
        const fetchedCfg = await fetchLevelCfg(level.name);
        if (isLatestLoad) {
          setCfg(fetchedCfg);
          setSavedCfg(fetchedCfg);
          setLoadedLevel(level);
        }
      } catch (error) {
        if (isLatestLoad) {
          onError(`level.cfg ${errorMessage(error)}`);
          setLoadedLevel(level); // loaded as far as it can be
        }
      }
    };
    loadCfg();
    return () => {
      isLatestLoad = false;
    };
  }, [level, onError]);

  const change = (changes: Partial<LevelCfg>) => setCfg((current) => ({ ...current, ...changes }));

  // whether it saved
  const save = async (): Promise<boolean> => {
    if (!level) {
      return false;
    }
    try {
      await saveLevelCfg(level.name, cfg);
      setSavedCfg(cfg);
      return true;
    } catch (error) {
      onError(saveErrorText("level.cfg", error));
      return false;
    }
  };

  return { cfg, change, unsaved: !sameCfg(cfg, savedCfg), save, isLoaded: level !== null && loadedLevel === level };
}
