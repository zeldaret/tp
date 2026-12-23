export const canvas = { width: 1600, height: 740 };

export const chip = { width: 390, height: 56, gap: 8, top: 0, leftX: 0, rightX: 1210 };

export const bottomRow = { top: 684, width: 385, gap: 20, left: 405 };

export const gamepadArt = { left: 520, top: 34, width: 560 };

export const deadzone = { top: 540, left: 400, width: 395, gap: 14, height: 132, gate: 112, pad: 12 };

export const keyboardArt = { left: 420, top: 50 };

export const columns: readonly (readonly number[])[] = [
  [4, 12, 13, 14, 15, 8, 9, 10, 11],
  [5, 6, 3, 2, 0, 1, 16, 17, 18, 19],
  [7, 21],
];
