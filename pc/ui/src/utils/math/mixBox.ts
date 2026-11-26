import type { TBox } from "@/types/layout";
import { mix } from "./mix";

export function mixBox(from: TBox, to: TBox, amount: number): TBox {
  return {
    left: mix(from.left, to.left, amount),
    top: mix(from.top, to.top, amount),
    width: mix(from.width, to.width, amount),
    height: mix(from.height, to.height, amount),
  };
}
