export function smoothStep(progress: number): number {
  return progress * progress * (3 - 2 * progress);
}
