import { clamp } from "@/utils/math/clamp";

export function followOffset(top: number, height: number, offset: number, viewHeight: number, maxOffset: number): number {
  const margin = Math.round(Math.min(viewHeight * 0.18, height));

  if (top - margin < offset) return clamp(top - margin, 0, maxOffset);
  if (top + height + margin > offset + viewHeight) return clamp(top + height + margin - viewHeight, 0, maxOffset);

  return offset;
}
