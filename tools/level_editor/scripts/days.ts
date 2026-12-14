// the days players see things happened on, from the level server's timestamps

const twoDigits = (number: number) => String(number).padStart(2, "0");

// the server's timestamps are in UTC; a day is the day it was where the player is, as YYYY-MM-DD
export function dayOf(timestamp: string): string {
  const time = new Date(timestamp);
  return `${time.getFullYear()}-${twoDigits(time.getMonth() + 1)}-${twoDigits(time.getDate())}`;
}
