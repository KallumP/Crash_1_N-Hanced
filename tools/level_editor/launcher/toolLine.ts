// a field of a line the tools say for the launcher, which splits it at its tabs

// text with its tabs and line ends made spaces, so it fits between a line's tabs
export const oneLine = (text: string) => text.replace(/[\t\r\n]/g, " ");
