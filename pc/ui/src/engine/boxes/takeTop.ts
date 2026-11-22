import type { TBox } from "@/types/layout";

export function takeTop(box: TBox, height: number, gap: number): [TBox, TBox] {
  const h = Math.round(height);
  const g = Math.round(gap);

  return [
    { left: box.left, top: box.top, width: box.width, height: h },
    { left: box.left, top: box.top + h + g, width: box.width, height: box.height - h - g },
  ];
}
