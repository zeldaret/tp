import type { TBox } from "@/types/layout";

export function snapBox(box: TBox): TBox {
  const left = Math.round(box.left);
  const top = Math.round(box.top);

  return { left, top, width: Math.round(box.left + box.width) - left, height: Math.round(box.top + box.height) - top };
}
