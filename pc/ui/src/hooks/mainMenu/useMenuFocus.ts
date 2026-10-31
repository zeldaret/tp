import { useState } from "react";
import { EMenuKey } from "@/types/input";
import { EMenuZone } from "@/types/mainMenu";
import type { TMenuEntry, TMenuFocus, TMenuNavigation } from "@/types/mainMenu";
import { useUiSound } from "@/hooks";
import { BOTTOM_ITEMS } from "@/parts/mainMenu/buttons/MenuSecondary";
import { morePanelItems } from "@/parts/mainMenu/panels/MorePanel";

function focusedEntry(focus: TMenuFocus, items: readonly TMenuEntry[]): TMenuEntry | undefined {
  if (focus.zone === EMenuZone.More) return morePanelItems[focus.index];
  if (focus.zone === EMenuZone.Bottom) return BOTTOM_ITEMS[focus.index];

  return items[focus.index];
}

function moveFocus(focus: TMenuFocus, key: EMenuKey, mainCount: number): TMenuFocus {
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

export function useMenuFocus(items: readonly TMenuEntry[]): TMenuNavigation {
  const sound = useUiSound();
  const [focus, setFocus] = useState<TMenuFocus>({ zone: EMenuZone.Main, index: 0 });

  const isFocused = (zone: EMenuZone, index: number): boolean => focus.zone === zone && focus.index === index;

  const focusOn = (next: TMenuFocus): void => {
    if (isFocused(next.zone, next.index)) return;

    sound.hover();
    setFocus(next);
  };

  const move = (key: EMenuKey): void => focusOn(moveFocus(focus, key, items.length));

  return { focus, entry: focusedEntry(focus, items), setFocus, focusOn, move, isFocused };
}
