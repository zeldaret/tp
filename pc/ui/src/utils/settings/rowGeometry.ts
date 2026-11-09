import type { TRowGeometry } from "@/types/settings";

export function rowGeometry(width: number, height: number, px: (basePixels: number) => number): TRowGeometry {
  const labelWidth = Math.round(width * 0.46);
  const padLeft = px(26);
  const arrowSize = Math.round(height * 0.44);
  const arrowGap = px(8);
  const rightPad = px(14);
  const controlWidth = Math.round(width - labelWidth - rightPad - 2 * (arrowSize + arrowGap));
  const controlHeight = Math.round(height * 0.66);

  return { labelWidth, padLeft, arrowSize, arrowGap, rightPad, controlWidth, controlHeight };
}
