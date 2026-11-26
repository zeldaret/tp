import { EPauseZone } from "@/types/pause";
import type { TPauseEntry, TPauseFocus } from "@/types/pause";
import { pauseBottomItems, pauseMainItems, pauseMoreItems } from "@/parts/pause/pauseItems";

export function focusedPauseEntry(focus: TPauseFocus): TPauseEntry | undefined {
  if (focus.zone === EPauseZone.More) return pauseMoreItems[focus.index];
  if (focus.zone === EPauseZone.Bottom) return pauseBottomItems[focus.index];

  return pauseMainItems[focus.index];
}
