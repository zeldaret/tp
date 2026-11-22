import { clamp } from "./clamp";

export function phase(progress: number, start: number, end: number): number {
  return clamp((progress - start) / (end - start), 0, 1);
}
