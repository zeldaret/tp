import { getMaxScroll, getScrollY, scrollTo } from "creact";
import type { CrNodeHandle } from "creact";
import { clamp } from "@/utils/math/clamp";

export function scrollViewBy(view: CrNodeHandle | null, delta: number): void {
  if (!view) return;

  scrollTo(view, clamp(getScrollY(view) + delta, 0, getMaxScroll(view)));
}
