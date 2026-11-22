import { clamp } from "./clamp";

export function quantize(value: number, min: number, max: number, step: number): number {
  const snapped = min + Math.round((value - min) / step) * step;

  return Number(clamp(snapped, min, max).toFixed(6));
}
