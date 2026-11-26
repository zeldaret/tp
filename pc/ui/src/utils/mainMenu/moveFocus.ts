import { EMenuKey } from "@/types/input";
import { EMenuZone } from "@/types/mainMenu";
import type { TMenuFocus } from "@/types/mainMenu";
import { BOTTOM_ITEMS } from "@/parts/mainMenu/buttons/MenuSecondary";
import { morePanelItems } from "@/parts/mainMenu/panels/MorePanel";

export function moveFocus(focus: TMenuFocus, key: EMenuKey, mainCount: number): TMenuFocus {
  const { zone, index } = focus;

  if (zone === EMenuZone.More) {
    if (key === EMenuKey.Up) return { zone, index: Math.max(0, index - 1) };
    if (key === EMenuKey.Down) return { zone, index: Math.min(morePanelItems.length - 1, index + 1) };

    return focus;
  }

  if (zone === EMenuZone.Bottom) {
    if (key === EMenuKey.Up) return { zone: EMenuZone.Main, index: mainCount - 1 };
    if (key === EMenuKey.Left) return { zone, index: Math.max(0, index - 1) };
    if (key === EMenuKey.Right) return { zone, index: Math.min(BOTTOM_ITEMS.length - 1, index + 1) };

    return focus;
  }

  if (key === EMenuKey.Up) return { zone, index: Math.max(0, index - 1) };
  if (key === EMenuKey.Down) return index + 1 < mainCount ? { zone, index: index + 1 } : { zone: EMenuZone.Bottom, index: 0 };

  return focus;
}
