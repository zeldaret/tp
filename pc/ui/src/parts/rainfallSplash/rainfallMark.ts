import type { TMarkCell, TTwilightMote } from "@/types/rainfallMark";

export const MARK_COLUMNS = 3;
export const MARK_ROWS = 4;
export const MARK_GAP = 1 / 6;

// Im rainfalling it

export const MARK_CELLS: readonly TMarkCell[] = [
  { x: 0, y: 0, color: "#8E77E0" },
  { x: 0, y: 1, color: "#6B55BE" },
  { x: 0, y: 2, color: "#5B47A8" },
  { x: 0, y: 3, color: "#4A3A8F" },
  { x: 1, y: 3, color: "#6B55BE" },
  { x: 2, y: 3, color: "#8E77E0" },
];

export const TWILIGHT_MOTES: readonly TTwilightMote[] = [
  { x: 1.208, y: 1.042, size: 0.375, color: "#3B2C72", delayMs: 0 },
  { x: 2.167, y: 1.667, size: 0.25, color: "#2E2258", delayMs: 600 },
  { x: 1.583, y: 2.333, size: 0.208, color: "#6B55BE", delayMs: 1100 },
  { x: 2.542, y: 1.083, size: 0.292, color: "#4A3A8F", delayMs: 1700 },
  { x: 1.208, y: 2.042, size: 0.188, color: "#8E77E0", delayMs: 2200 },
  { x: 2.25, y: 2.458, size: 0.25, color: "#5B47A8", delayMs: 2800 },
];
