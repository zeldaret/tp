export function strokeWidth(scale: number, basePixels = 2): number {
  return Math.max(1, Math.round(basePixels * scale));
}
