import type { TBox } from "@/types/layout";

export function takeBottom(box: TBox, height: number, gap: number): [TBox, TBox] {
  const h = Math.round(height);
  const g = Math.round(gap);

  return [
    { left: box.left, top: box.top, width: box.width, height: box.height - h - g },
    { left: box.left, top: box.top + box.height - h, width: box.width, height: h },
  ];
}
