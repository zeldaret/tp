import type {TBox} from "@/types/layout";

export function splitRow(box: TBox, ratio: number, gap: number): [TBox, TBox] {
  const g = Math.round(gap);
  const leftWidth = Math.round((box.width - g) * ratio);

  return [
    {left: box.left, top: box.top, width: leftWidth, height: box.height},
    {left: box.left + leftWidth + g, top: box.top, width: box.width - leftWidth - g, height: box.height},
  ];
}
