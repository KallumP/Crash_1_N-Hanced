// the selected object's settings, or the level's (its level.cfg) with nothing selected
import { useEffect, useRef, useState } from "react";
import type { LevelCfg } from "../api";
import { outlineChoices, type EditorAction, type EditorState } from "../editor";
import { useShiftHeld } from "../hooks/useShiftHeld";
import { enemyPath, inNodes, nodeCount, nodeHeading, nodeTurnedRound, pathPositions, turnedRound, withNodeAt } from "../enemyPaths";
import {
  BOX_TYPES,
  boxTypeName,
  hasNodes,
  hasOutlineModel,
  isSwitch,
  hasNumberSetting,
  hasPath,
  BOX_DROPS,
  CYCLE_MIN,
  NUMBER_SETTING_RULES,
  NUMBER_SETTINGS,
  numberSetting,
  settingMax,
  PATH_NODES_MAX,
  reverseButtonTitle,
  ROTATING_OBSTACLES,
  type BoxType,
  type LevelObject,
  type NumberSetting,
  type ObstacleType,
  type Vec3,
  objectType,
} from "../objects";
import { dropToFloor, type Triangle } from "../overlaps";
import {
  CAMERA_ANGLE_MAX,
  CAMERA_ANGLE_MIN,
  CAMERA_DISTANCE_MAX,
  CAMERA_DISTANCE_MIN,
  CAMERA_VIEWS,
  levelTurn,
  type Camera,
} from "../camera";
import { SKY_ROWS, type Sky } from "../sky";
import { isAudioSongName, MUSIC_VOLUME_MAX, MUSIC_VOLUME_MIN, songChoices, songLabel } from "../music";
import { defaultLevelTitle, drawableTitle } from "../levelTitle";
import { objectName } from "../objectNames";
import { CheckboxField, ChoiceField, ColourField, NumberField, SliderField, TextField } from "./Fields";
import "./PropertiesPanel.css";

const AXES = ["x", "y"] as const;
// each number setting's slider: its label, and its steps (a stone's start of
// its track, a speed times the game's own pace, a count of badgers, a bat
// roost's seconds between flocks, a gunman's range in metres, a mossy slide's
// length in metres, angle in degrees and rotation in degrees, and a spiked
// log's seconds between its pushes and seconds they're put off by)
// a number setting's slider for an object: a sliding pillar's or carrying
// platform's speed is in metres a second, and a rotating obstacle's every is the time a turn takes
// and its offset how far round its turn it starts, as a rising pillar's are
// the time a rise and fall takes and how far into it it starts
const METRES_A_SECOND: ObstacleType[] = ["sliding_pillar", "carrying_platform", "moving_platform", "lift_platform"];
function numberSlider(object: LevelObject, setting: NumberSetting): { label: string; step: number } {
  if (setting === "speed" && METRES_A_SECOND.includes(object.obstacle!)) {
    return { label: "speed m/s", step: 0.05 };
  }
  if (setting === "delay" && object.obstacle === "timed_plank") {
    return { label: "break delay s", step: CYCLE_MIN };
  }
  if (setting === "every" && ROTATING_OBSTACLES.includes(object.obstacle!)) {
    return { label: "turn time s", step: CYCLE_MIN };
  }
  if (setting === "offset" && ROTATING_OBSTACLES.includes(object.obstacle!)) {
    return { label: "rotation start offset s", step: 0.5 };
  }
  if (setting === "every" && object.obstacle === "rising_pillar") {
    return { label: "rise and fall time s", step: CYCLE_MIN };
  }
  if (setting === "offset" && object.obstacle === "rising_pillar") {
    return { label: "rise start offset s", step: 0.5 };
  }
  return NUMBER_SLIDERS[setting];
}

const NUMBER_SLIDERS: Record<NumberSetting, { label: string; step: number }> = {
  speed: { label: "speed ×", step: 0.25 },
  start: { label: "start", step: 0.05 },
  count: { label: "count", step: 1 },
  delay: { label: "delay s", step: CYCLE_MIN },
  range: { label: "range m", step: 1 },
  length: { label: "length m", step: 0.5 },
  angle: { label: "angle °", step: 1 },
  rotation: { label: "rotation °", step: 5 },
  every: { label: "every s", step: CYCLE_MIN },
  offset: { label: "offset s", step: 0.5 },
  platforms: { label: "platforms", step: 1 },
  radius: { label: "radius m", step: 0.5 },
  shake: { label: "shake before dropping s", step: CYCLE_MIN },
  down: { label: "time dropped s", step: CYCLE_MIN },
};
const NODE_AXES = ["x", "y", "z"] as const; // a path node can go anywhere, up and down too // z is the floor's height under the object, set by placing, dragging and Drop to floor
const TURNS = ["0", "90", "180", "270"] as const; // degrees, the turns the build does

export default function PropertiesPanel({ state, warnings, pathWarnings, outlineWarnings, startWarnings, scale, triangles, dispatch, levelCfg, levelName, songs, onLevelCfg }: {
  state: EditorState;
  warnings: Set<number>;
  pathWarnings: Set<number>; // the path enemies whose paths leave the floor or run through a wall
  outlineWarnings: Set<number>; // the outlines whose switch isn't in the level
  startWarnings: Set<number>; // the spawn and checkpoints where player 2 would start in a wall, or behind one
  scale: number;
  triangles: Triangle[]; // the level's, for dropping a box to the floor
  dispatch: (action: EditorAction) => void;
  levelCfg: LevelCfg | null; // null with no level open
  levelName: string; // the open level's folder name, whose words are its title if it doesn't set one
  songs: string[]; // the audio files in the level's folder, which it can pick as its song
  onLevelCfg: (changes: Partial<LevelCfg>) => void;
}) {
  const isShiftHeld = useShiftHeld();
  const index = state.selected;
  const object = index === null ? null : state.objects[index];
  const [hasNoFloor, setHasNoFloor] = useState(false); // the last drop found no floor below the box
  useEffect(() => setHasNoFloor(false), [object]);
  const grabbedPath = useRef<Vec3[] | null>(null); // the path as it was when its node slider was grabbed

  const change = (changes: Partial<LevelObject>) => {
    if (index !== null) {
      dispatch({ type: "update", index, changes });
    }
  };

  const renderPositionFields = (at: Vec3) => {
    const setAxis = (axis: number, value: number) => {
      change({ at: at.map((current, axisIndex) => (axisIndex === axis ? value : current)) as Vec3 });
    };
    // holding shift makes the arrows step in finer steps
    const step = isShiftHeld ? 0.01 : 0.1;
    return AXES.map((axis, axisIndex) => (
      <NumberField
        key={axis}
        label={axis}
        value={at[axisIndex]}
        step={step}
        onChange={(value) => setAxis(axisIndex, value)}
      />
    ));
  };

  const renderSwitchNumberField = (switchBox: LevelObject) => (
    <NumberField
      label="number"
      value={switchBox.switch!}
      step={1}
      min={1}
      onChange={(number) => change({ switch: Math.max(1, Math.round(number)) })}
    />
  );

  // ticking a box's outline makes it an outline of the level's first switch; unticking, a box again
  const toggleOutline = (isOutline: boolean, numbers: number[]) => {
    if (isOutline) {
      change({ outline: numbers[0] });
      return;
    }
    change({ outline: undefined });
  };

  // which switch an outline belongs to: the level's switches, and its own even if it's gone (which warns)
  const renderOutlineSwitchField = (box: LevelObject, numbers: number[]) => {
    const choices = [...new Set([...numbers, box.outline!])].sort((first, second) => first - second).map(String);
    return (
      <ChoiceField
        label="switch"
        value={String(box.outline)}
        choices={choices}
        onChange={(number) => change({ outline: Number(number) })}
      />
    );
  };

  const renderOutlineHint = (box: LevelObject, numbers: number[]) => {
    if (isSwitch(box)) {
      return renderSwitchOutlineHint(box, numbers);
    }
    if (numbers.length === 0) {
      return <p className="hint">Place a switch (! box) to make boxes outlines of it.</p>;
    }
    if (box.outline !== undefined && !hasOutlineModel(box.box!)) {
      return <p className="hint">The game only has outlines of plain and iron boxes, so this one is hidden until its switch is hit.</p>;
    }
    return null;
  };

  const renderSwitchOutlineHint = (switchBox: LevelObject, numbers: number[]) => {
    if (switchBox.outline !== undefined) {
      return <p className="hint">Hidden until switch {switchBox.outline} is hit; its own outlines fill in when it's hit.</p>;
    }
    if (numbers.length === 0) {
      return <p className="hint">A switch can be an outline of another switch that fills in no other switch.</p>;
    }
    return null;
  };

  const renderOutlineFields = (box: LevelObject) => {
    const numbers = outlineChoices(state.objects, index!);
    const isOutline = box.outline !== undefined;
    return (
      <>
        <CheckboxField
          label="outline"
          checked={isOutline}
          disabled={!isOutline && numbers.length === 0}
          onChange={(checked) => toggleOutline(checked, numbers)}
        />
        {isOutline && renderOutlineSwitchField(box, numbers)}
        {renderOutlineHint(box, numbers)}
      </>
    );
  };

  const renderSwitchFields = (box: LevelObject) => (
    <>
      {isSwitch(box) && renderSwitchNumberField(box)}
      {renderOutlineFields(box)}
    </>
  );

  // what a ? box drops when broken
  const renderDropField = (box: LevelObject) => (
    <ChoiceField
      label="drop"
      hint="What it drops when broken: wumpa, or an extra life."
      value={box.drop ?? "wumpa"}
      choices={BOX_DROPS}
      onChange={(drop) => change({ drop })}
    />
  );

  const renderBoxFields = (box: LevelObject) => (
    <>
      <ChoiceField
        label="type"
        value={boxTypeName(box.box!)}
        choices={Object.keys(BOX_TYPES) as BoxType[]}
        onChange={(boxType) => change({ box: boxType })}
      />
      {renderSwitchFields(box)}
      {boxTypeName(box.box!) === "question" && renderDropField(box)}
      <NumberField
        label="stack"
        value={box.stack}
        step={1}
        min={1}
        onChange={(stack) => change({ stack: Math.max(1, Math.round(stack)) })}
      />
    </>
  );

  // how far the level's objects are turned, as the build turns them (none until its level.cfg is read)
  const objectTurn = () => {
    if (!levelCfg) {
      return 0;
    }
    return levelTurn(levelCfg.turn, levelCfg.camera);
  };

  // the selected node of a path enemy's path, or leader bats' second leader: where it is in blender
  const renderNodeFields = (enemy: LevelObject, node: number) => {
    const turn = objectTurn();
    const position = pathPositions(enemy, turn, scale)[node];
    const setAxis = (axis: number, value: number) => {
      const moved = position.map((current, axisIndex) => (axisIndex === axis ? value : current)) as Vec3;
      change({ path: withNodeAt(enemy, node, moved, turn, scale) });
    };
    const step = isShiftHeld ? 0.01 : 0.1;
    return (
      <>
        <h3>{nodeHeading(enemy, node)}</h3>
        {NODE_AXES.map((axis, axisIndex) => (
          <NumberField key={axis} label={axis} value={position[axisIndex]} step={step} onChange={(value) => setAxis(axisIndex, value)} />
        ))}
      </>
    );
  };

  // how many nodes a path enemy's path has: each count respaces the path
  // as it was when the slider was grabbed, so sliding down and back keeps its
  // shape, and the whole slide is one change to undo
  const renderNodeSlider = (enemy: LevelObject) => {
    const turn = objectTurn();
    const grab = () => {
      grabbedPath.current = enemyPath(enemy, turn, scale);
      dispatch({ type: "checkpoint" });
    };
    const changeCount = (count: number) => {
      const path = inNodes(grabbedPath.current ?? enemyPath(enemy, turn, scale), count);
      if (index !== null) {
        dispatch({ type: "update", index, changes: { path }, record: false });
      }
    };
    return <SliderField label="nodes" value={nodeCount(enemy)} min={2} max={PATH_NODES_MAX} onGrab={grab} onChange={changeCount} />;
  };

  // an enemy's number setting (a path enemy's speed, a rolling stone's start, a
  // badger's count) in its range; the whole slide is one change to undo
  const renderNumberSlider = (enemy: LevelObject, setting: NumberSetting) => {
    const changeSetting = (value: number) => {
      if (index !== null) {
        dispatch({ type: "update", index, changes: { [setting]: value }, record: false });
      }
    };
    const { min } = NUMBER_SETTING_RULES[setting];
    const max = settingMax(setting, objectType(enemy));
    const { label, step } = numberSlider(enemy, setting);
    return (
      <SliderField
        key={setting}
        label={label}
        value={numberSetting(enemy, setting)}
        min={min}
        max={max}
        step={step}
        onGrab={() => dispatch({ type: "checkpoint" })}
        onChange={changeSetting}
      />
    );
  };

  // the sliders for each number setting an enemy has
  const renderNumberSliders = (enemy: LevelObject) =>
    NUMBER_SETTINGS.filter((setting) => hasNumberSetting(enemy, setting)).map((setting) => renderNumberSlider(enemy, setting));

  // turns an enemy's path round, so it starts at the other end; a selected node stays selected
  const renderTurnRoundButton = (enemy: LevelObject) => {
    const turnRound = () => {
      const turn = objectTurn();
      change({ path: turnedRound(enemy, turn, scale) });
      if (index !== null && state.selectedNode !== null) {
        dispatch({ type: "selectNode", index, node: nodeTurnedRound(state.selectedNode, nodeCount(enemy)) });
      }
    };
    return (
      <button className="drop" onClick={turnRound} title="It starts at the solid end, and turns round at the faded one">
        Reverse direction
      </button>
    );
  };

  // which way a rolling stone rolls first, a fish leaps or a rotating obstacle
  // goes round: the way the editor shows it, or the other way
  const renderReverseButton = (selected: LevelObject, title: string) => (
    <button className="drop" onClick={() => change({ reverse: selected.reverse ? undefined : true })} title={title}>
      Reverse direction
    </button>
  );

  const renderReverseButtonIfAny = (selected: LevelObject) => {
    const title = reverseButtonTitle(selected);
    if (title === undefined) {
      return null;
    }
    return renderReverseButton(selected, title);
  };


  // raise is its height above the floor, kept as it's dragged about
  const renderObjectFields = (selected: LevelObject) => (
    <>
      <h3>{objectName(selected)}</h3>
      {selected.kind === "box" && renderBoxFields(selected)}
      {renderPositionFields(selected.at)}
      <NumberField label="raise" value={selected.raise} step={isShiftHeld ? 0.01 : 0.1} onChange={(raise) => change({ raise })} />
    </>
  );

  // lowers the box onto the floor below it, just clear of it
  const dropBox = (box: LevelObject) => {
    const z = dropToFloor(box, scale, triangles);
    if (z === null) {
      setHasNoFloor(true);
      return;
    }
    change({ at: [box.at[0], box.at[1], z] });
  };

  const renderDropButton = (box: LevelObject) => (
    <>
      <button className="drop" onClick={() => dropBox(box)}>Drop to floor</button>
      {hasNoFloor && <p className="warning">There's no floor below this box.</p>}
    </>
  );

  const renderOverlapNote = () => <p className="warning">This box is in a wall or another box.</p>;

  // the title the level's loading screen shows; saved to its level.cfg with the rest
  const renderTitleField = (title: string) => (
    <TextField
      label="title"
      hint={'The name the loading screen shows under "LOADING" (the folder\'s name if empty), in the game\'s letters: only letters, spaces and full stops. To get a custom loading screen instead, put a loading.png (432 by 144) in the level\'s folder.'}
      value={title}
      placeholder={defaultLevelTitle(levelName)}
      onChange={(typed) => onLevelCfg({ title: drawableTitle(typed) })}
    />
  );

  const renderLevelFields = (cfg: LevelCfg) => (
    <>
      <h3>Level</h3>
      {renderTitleField(cfg.title)}
    </>
  );

  // the turn and scale the level's map is built with; saved to its level.cfg with the rest
  const renderModelFields = (cfg: LevelCfg) => {
    const turn = String(cfg.turn) as (typeof TURNS)[number];
    return (
      <>
        <h3>3D model</h3>
        <ChoiceField
          label="turn"
          hint="Turns the level in the game, so its route runs the way Crash faces."
          value={TURNS.includes(turn) ? turn : "0"}
          choices={TURNS}
          onChange={(degrees) => onLevelCfg({ turn: Number(degrees) })}
        />
        <NumberField
          label="scale"
          hint="The game's units a metre (400 is normal). A bigger scale makes the map bigger in the game, so boxes look smaller on it."
          value={cfg.scale}
          step={50}
          min={1}
          onChange={(units) => onLevelCfg({ scale: Math.max(1, Math.round(units)) })}
        />
      </>
    );
  };

  // the two colours, split as they are on the game's screen
  const renderSkyPreview = (sky: Sky) => (
    <div className="sky-preview">
      <div style={{ height: `${(100 * sky.split) / SKY_ROWS}%`, background: `rgb(${sky.top.join(",")})` }} />
      <div style={{ flex: 1, background: `rgb(${sky.bottom.join(",")})` }} />
    </div>
  );

  // the sky behind the level in the game; saved to its level.cfg with the turn and scale
  const renderSkyFields = (sky: Sky) => {
    const changeSky = (changes: Partial<Sky>) => onLevelCfg({ sky: { ...sky, ...changes } });
    return (
      <>
        <h3>Sky</h3>
        {renderSkyPreview(sky)}
        <ColourField label="top" hint="Fills the game's screen down to split." value={sky.top} onChange={(top) => changeSky({ top })} />
        <ColourField label="bottom" hint="Fills the rest of the screen, under split." value={sky.bottom} onChange={(bottom) => changeSky({ bottom })} />
        <NumberField
          label="split"
          hint={`How many of the screen's ${SKY_ROWS} rows the top colour fills.`}
          value={sky.split}
          step={4}
          min={0}
          onChange={(rows) => changeSky({ split: Math.min(SKY_ROWS, Math.max(0, Math.round(rows))) })}
        />
      </>
    );
  };

  // how the follow camera looks at crash in the game; saved to its level.cfg with the rest
  const renderCameraFields = (camera: Camera) => {
    const changeCamera = (changes: Partial<Camera>) => onLevelCfg({ camera: { ...camera, ...changes } });
    return (
      <>
        <h3>Camera</h3>
        <ChoiceField label="view" hint="Behind Crash, or side to watch him from the side as he runs left to right." value={camera.view} choices={CAMERA_VIEWS} onChange={(view) => changeCamera({ view })} />
        <SliderField
          label="distance ×"
          hint="How far the camera is from Crash, times its usual distance."
          value={camera.distance}
          min={CAMERA_DISTANCE_MIN}
          max={CAMERA_DISTANCE_MAX}
          step={0.25}
          onGrab={() => {}}
          onChange={(distance) => changeCamera({ distance })}
        />
        <SliderField
          label="angle °"
          hint="How far above Crash it looks down from (42 is usual)."
          value={camera.angle}
          min={CAMERA_ANGLE_MIN}
          max={CAMERA_ANGLE_MAX}
          onGrab={() => {}}
          onChange={(angle) => changeCamera({ angle })}
        />
      </>
    );
  };

  // what the Music section says about the song picked
  const musicHint = (music: string) => {
    if (isAudioSongName(music)) {
      return `${music}, in the level's folder, plays on a loop, through aku aku's invincibility too.`;
    }
    return "The song of the game's levels named. A song starred has no aku aku song, so his invincibility keeps the level's playing.";
  };

  // how loud the level's own song plays, a percent of the game's music loudness
  const renderMusicVolumeField = (musicVolume: number) => (
    <SliderField
      label="volume %"
      hint="At 100% it's as loud as the game's music."
      value={musicVolume}
      min={MUSIC_VOLUME_MIN}
      max={MUSIC_VOLUME_MAX}
      step={5}
      onGrab={() => {}}
      onChange={(volume) => onLevelCfg({ musicVolume: volume })}
    />
  );

  // the music the level plays in the game; saved to its level.cfg with the rest
  const renderMusicFields = (music: string, musicVolume: number) => (
    <>
      <h3>Music</h3>
      <ChoiceField label="song" hint={`${musicHint(music)} Put an .mp3, .ogg, .flac or .wav in the level's folder to pick it here.`} value={music} choices={songChoices(songs, music)} labelOf={songLabel} onChange={(name) => onLevelCfg({ music: name })} />
      {isAudioSongName(music) && renderMusicVolumeField(musicVolume)}
    </>
  );

  const renderHint = () => (
    <p className="hint">
      Click an object to select it, then drag it across the floor. Pick something under Place and click the floor to add one.
      Hover a setting's underlined name to see what it does, and build the level to see and hear them in the game.
    </p>
  );

  return (
    <aside className="panel">
      {object && index !== null ? (
        <>
          {renderObjectFields(object)}
          {hasPath(object) && renderNodeSlider(object)}
          {renderNumberSliders(object)}
          {hasPath(object) && renderTurnRoundButton(object)}
          {renderReverseButtonIfAny(object)}
          {hasNodes(object) && state.selectedNode !== null && renderNodeFields(object, state.selectedNode)}
          {object.kind === "box" && renderDropButton(object)}
          {warnings.has(index) && renderOverlapNote()}
          {outlineWarnings.has(index) && <p className="error">There's no switch {object.outline} in the level: pick another, or the level won't build.</p>}
          {pathWarnings.has(index) && <p className="warning">This path leaves the floor or runs through a wall.</p>}
          {startWarnings.has(index) && <p className="warning">In two-player, player 2 starts in a wall here, or behind one: leave two boxes of floor clear to the right.</p>}
          <button className="delete" onClick={() => dispatch({ type: "remove", index })}>Delete</button>
        </>
      ) : (
        <>
          {levelCfg && renderLevelFields(levelCfg)}
          {levelCfg && renderModelFields(levelCfg)}
          {levelCfg && renderCameraFields(levelCfg.camera)}
          {levelCfg && renderSkyFields(levelCfg.sky)}
          {levelCfg && renderMusicFields(levelCfg.music, levelCfg.musicVolume)}
          {renderHint()}
        </>
      )}
    </aside>
  );
}
