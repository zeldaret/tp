import { EMenuKey } from "@/types/input";
import { EPauseZone } from "@/types/pause";
import type { TPauseFocus } from "@/types/pause";
import { pauseBottomItems, pauseMainItems, pauseMoreItems } from "@/parts/pause/pauseItems";

export function movePauseFocus(focus: TPauseFocus, key: EMenuKey): TPauseFocus {
  const { zone, index } = focus;

  if (zone === EPauseZone.More) {
    if (key === EMenuKey.Up) return { zone, index: Math.max(0, index - 1) };
    if (key === EMenuKey.Down) return { zone, index: Math.min(pauseMoreItems.length - 1, index + 1) };

    return focus;
  }

  if (zone === EPauseZone.Bottom) {
    if (key === EMenuKey.Up) return { zone: EPauseZone.Main, index: pauseMainItems.length - 1 };
    if (key === EMenuKey.Left) return { zone, index: Math.max(0, index - 1) };
    if (key === EMenuKey.Right) return { zone, index: Math.min(pauseBottomItems.length - 1, index + 1) };

    return focus;
  }

  if (key === EMenuKey.Up) return { zone, index: Math.max(0, index - 1) };
  if (key === EMenuKey.Down) return index + 1 < pauseMainItems.length ? { zone, index: index + 1 } : { zone: EPauseZone.Bottom, index: 0 };

  return focus;
}
