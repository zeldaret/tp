import { EPauseZone } from "@/types/pause";
import type { TPauseEntry, TPauseFocus } from "@/types/pause";
import { pauseBottomItems, pauseMainItems } from "@/parts/pause/pauseItems";

export function focusedPauseEntry(focus: TPauseFocus, moreItems: readonly TPauseEntry[]): TPauseEntry | undefined {
  if (focus.zone === EPauseZone.More) return moreItems[focus.index];
  if (focus.zone === EPauseZone.Bottom) return pauseBottomItems[focus.index];

  return pauseMainItems[focus.index];
}
