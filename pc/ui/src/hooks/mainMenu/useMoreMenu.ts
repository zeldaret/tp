import { useState } from "react";
import type { ESound } from "@/types/bridge";
import { EMenuItem, EMenuZone } from "@/types/mainMenu";
import type { TMenuEntry, TMenuFocus, TMoreMenu } from "@/types/mainMenu";
import { useUiSound } from "@/hooks";

export function useMoreMenu(items: readonly TMenuEntry[], setFocus: (next: TMenuFocus) => void, startOpen: boolean): TMoreMenu {
  const sound = useUiSound();
  const [isOpen, setIsOpen] = useState(startOpen);

  const open = (): void => {
    sound.hover();
    setIsOpen(true);
    setFocus({ zone: EMenuZone.More, index: 0 });
  };

  const close = (closeSound: ESound): void => {
    sound.play(closeSound);
    setIsOpen(false);
    const more = items.findIndex((entry) => entry.key === EMenuItem.More);
    setFocus({ zone: EMenuZone.Main, index: Math.max(0, more) });
  };

  return { isOpen, open, close };
}
