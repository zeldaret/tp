import { EMenuKey } from "@/types/input";
import { clamp } from "@/utils/math/clamp";

export function moveGridFocus(index: number, key: EMenuKey, columns: number, count: number): number {
  if (key === EMenuKey.Left) return clamp(index - 1, 0, count - 1);
  if (key === EMenuKey.Right) return clamp(index + 1, 0, count - 1);
  if (key === EMenuKey.Up) return index - columns >= 0 ? index - columns : index;
  if (key === EMenuKey.Down) return index + columns < count ? index + columns : index;

  return index;
}
