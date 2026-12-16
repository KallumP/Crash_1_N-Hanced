// helpers shared by the editor's, the level build's and the tools' tests
import { afterEach, beforeEach, expect } from "vitest";
import type { EnemyType, LevelObject, ObstacleType } from "../src/objects";

type Vector = readonly number[];

// each of a vector's values is close to the wanted one (to toBeCloseTo's default digits)
export function expectCloseTo(vector: Vector, wanted: Vector): void {
  expect(vector.length).toBe(wanted.length);
  wanted.forEach((value, axis) => expect(vector[axis]).toBeCloseTo(value));
}

// a value, or each of a point's values, is within tolerance of the wanted one
export function expectNear(point: Vector | number, wanted: Vector | number, tolerance: number): void {
  const points = [point].flat();
  const wantedPoints = [wanted].flat();
  expect(points.length).toBe(wantedPoints.length);
  wantedPoints.forEach((value, axis) => expect(Math.abs(points[axis] - value)).toBeLessThanOrEqual(tolerance));
}

// values rounded to a thousandth, with -0 made 0 (toEqual tells them apart)
export const noMinusZero = (values: Vector): number[] => values.map((value) => Math.round(value * 1000) / 1000 + 0);

// an enemy of a type, standing at the origin unless more says otherwise
export const enemyObject = (type: EnemyType, more: Partial<LevelObject> = {}): LevelObject =>
  ({ kind: "enemy", enemy: type, at: [0, 0, 0], raise: 0, stack: 1, ...more });

// an obstacle of a type, at the origin unless more says otherwise
export const obstacleObject = (type: ObstacleType, more: Partial<LevelObject> = {}): LevelObject =>
  ({ kind: "obstacle", obstacle: type, at: [0, 0, 0], raise: 0, stack: 1, ...more });

// a stand-in for fetch answering each request with the next answer (the last
// one over again once they run out), and the requests it was sent
export function standInFetch(...answers: { body: unknown; status?: number }[]) {
  const requests: { url: string; init?: RequestInit }[] = [];
  const fetchUrl = async (url: string, init?: RequestInit) => {
    requests.push({ url, init });
    const { body, status = 200 } = answers[Math.min(requests.length, answers.length) - 1];
    return new Response(body === undefined ? null : JSON.stringify(body), { status });
  };
  return { fetchUrl, requests };
}

// a stand-in for fetch answering every request with body
export const answering = (body: unknown, status?: number) => standInFetch({ body, status });

export const sentHeader = (init: RequestInit | undefined, name: string) =>
  new Headers(init?.headers).get(name);

// runs each test of the file in the time zone zone, then puts the zone it had back
export function inTimeZone(zone: string): void {
  let ownZone: string | undefined;
  beforeEach(() => {
    ownZone = process.env.TZ;
    process.env.TZ = zone;
  });
  afterEach(() => {
    if (ownZone === undefined) {
      delete process.env.TZ;
    } else {
      process.env.TZ = ownZone;
    }
  });
}
