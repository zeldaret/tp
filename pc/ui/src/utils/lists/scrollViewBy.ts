import { getMaxScroll, getScrollY, scrollTo } from "@getcreact/creact";
import type { CrElement } from "@getcreact/creact";
import { clamp } from "@/utils/math/clamp";

export function scrollViewBy(view: CrElement | null, delta: number): void {
  if (!view) return;

  scrollTo(view, clamp(getScrollY(view) + delta, 0, getMaxScroll(view)));
}
