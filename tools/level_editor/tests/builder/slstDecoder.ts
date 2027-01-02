// decoding sort list items the way the game does (SlstUpdate in src/slst.cpp), to
// check what the level build writes

// a sort list item's length, type and its 16 bit words after them
export function slstWords(item: Buffer): { length: number; type: number; words: number[] } {
  const length = item.readUInt16LE(0);
  const words = Array.from({ length }, (_, index) => item.readUInt16LE(4 + 2 * index));
  return { length, type: item.readUInt16LE(2), words };
}

const SLST_WIDE_CHANGE = 3; // a custom level's wide change (src/pc/slst_wide.h)
const SLST_WIDE_SINGLE = 0x8000;

function wideRuns(words: number[], at: number): { runs: { place: number; ids: number[] }[]; next: number } {
  const runs = [];
  let cursor = at + 1;
  for (let k = 0; k < words[at]; k++) {
    if (words[cursor] & SLST_WIDE_SINGLE) {
      runs.push({ place: words[cursor] & ~SLST_WIDE_SINGLE, ids: [words[cursor + 1]] });
      cursor += 2;
      continue;
    }
    const count = words[cursor + 1];
    runs.push({ place: words[cursor], ids: words.slice(cursor + 2, cursor + 2 + count) });
    cursor += 2 + count;
  }
  return { runs, next: cursor };
}

// SlstWideApply in src/pc/slst_wide.cpp
function wideDecode(words: number[], source: number[], forward: boolean): number[] {
  const removes = wideRuns(words, 0);
  const adds = wideRuns(words, removes.next);
  const [taken, put] = forward ? [removes.runs, adds.runs] : [adds.runs, removes.runs];
  const takenPlaces = new Set(taken.flatMap(({ place, ids }) => ids.map((_, k) => place + k)));
  const result = source.filter((_, place) => !takenPlaces.has(place));
  for (const { place, ids } of put) {
    result.splice(place, 0, ...ids);
  }
  return result;
}

// SlstUpdate on source (a list of poly ids): a full list is copied, a wide change applied. the build writes no other
export function slstDecode(item: Buffer, source: number[], forward: boolean): number[] {
  const { type, words } = slstWords(item);
  if (!(type & 1)) {
    return words;
  }
  if (type !== SLST_WIDE_CHANGE) {
    throw new Error(`a change of type ${type}, which the build doesn't write`);
  }
  return wideDecode(words, source, forward);
}

// each point's list, as LevelUpdate gets it walking the whole path from its first point (forward) or its last
export function slstWalk(items: Buffer[], forward = true): number[][] {
  const last = items.length - 1;
  if (forward) {
    const lists = [slstDecode(items[0], [], true)];
    for (let k = 1; k < last; k++) {
      lists.push(slstDecode(items[k], lists[lists.length - 1], true));
    }
    return lists;
  }
  const lists = [slstDecode(items[last], [], false)];
  for (let k = last - 1; k > 0; k--) {
    lists.unshift(slstDecode(items[k], lists[0], false));
  }
  return lists;
}
