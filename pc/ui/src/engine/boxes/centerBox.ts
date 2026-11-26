import type { TBox } from "@/types/layout";
import { snapBox } from "./snapBox";

export function centerBox(area: TBox, width: number, height: number): TBox {
  return snapBox({ left: area.left + (area.width - width) / 2, top: area.top + (area.height - height) / 2, width, height });
}
