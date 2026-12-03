import { useState } from "react";
import { EMenuKey } from "@/types/input";
import type { EMenuItem, EMenuZone } from "@/types/mainMenu";
import type { TMenuEntry, TMenuFocus, TMenuNavigation } from "@/types/mainMenu";
import { useUiSound } from "@/hooks";
import { focusedEntry } from "@/utils/mainMenu/focusedEntry";
import { moveFocus } from "@/utils/mainMenu/moveFocus";
import { returnFocus } from "@/utils/mainMenu/returnFocus";

export function useMenuFocus(items: readonly TMenuEntry[], initial?: EMenuItem): TMenuNavigation {
  const sound = useUiSound();
  const [focus, setFocus] = useState<TMenuFocus>(() => returnFocus(items, initial));

  const isFocused = (zone: EMenuZone, index: number): boolean => focus.zone === zone && focus.index === index;

  const focusOn = (next: TMenuFocus): void => {
    if (isFocused(next.zone, next.index)) return;

    sound.hover();
    setFocus(next);
  };

  const move = (key: EMenuKey): void => focusOn(moveFocus(focus, key, items.length));

  return { focus, entry: focusedEntry(focus, items), setFocus, focusOn, move, isFocused };
}
