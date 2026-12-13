import { EMenuKey } from "@/types/input";
import { EMenuZone } from "@/types/mainMenu";
import type { TMenuFocus } from "@/types/mainMenu";
import { BOTTOM_ITEMS } from "@/parts/mainMenu/buttons/MenuSecondary";
import { moveFocus } from "./moveFocus";

export function movePhoneFocus(focus: TMenuFocus, key: EMenuKey, mainCount: number): TMenuFocus {
  const { zone, index } = focus;
  const lastBottom = BOTTOM_ITEMS.length - 1;

  if (zone === EMenuZone.Bottom) {
    if (key === EMenuKey.Left) return index === 0 ? { zone: EMenuZone.Main, index: 0 } : { zone, index: index - 1 };
    if (key === EMenuKey.Right) return { zone, index: Math.min(lastBottom, index + 1) };

    return moveFocus(focus, key, mainCount);
  }

  if (zone !== EMenuZone.Main) return moveFocus(focus, key, mainCount);

  if (index === 0) {
    if (key === EMenuKey.Right && mainCount > 1) return { zone, index: 1 };

    return focus;
  }

  if (key === EMenuKey.Left) return { zone, index: 0 };
  if (key === EMenuKey.Up) return { zone, index: Math.max(1, index - 1) };
  if (key === EMenuKey.Down) return index + 1 < mainCount ? { zone, index: index + 1 } : { zone: EMenuZone.Bottom, index: 0 };

  return focus;
}
